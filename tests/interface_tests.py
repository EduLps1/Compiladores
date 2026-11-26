"""Check the compiled bridge and real HTTP commands without a browser dependency."""
import functools
import importlib.util
import json
from pathlib import Path
import subprocess
import sys
import threading
from urllib.error import HTTPError
from urllib.request import Request, urlopen

engine = Path(sys.argv[1]).resolve()

def execute(rows, columns, seed, commands):
    result = subprocess.run([str(engine), str(rows), str(columns), str(seed)],
                            input=''.join(c + '\n' for c in commands),
                            text=True, capture_output=True, timeout=5, check=True)
    return [json.loads(line) for line in result.stdout.splitlines()]

for rows, columns in [(3, 3), (10, 10), (30, 30), (3, 30), (30, 3)]:
    initial = execute(rows, columns, 42, [])[0]
    assert initial['rows'] == rows and initial['columns'] == columns
    assert initial['minimum'] * 10 >= initial['maximum'] * 6
    assert 1 <= initial['origin'][0] <= min((3*rows+9)//10, rows//2)
    assert 1 <= initial['origin'][1] <= min((3*columns+9)//10, columns//2)
    commands = ['move(true)', 'move(1000)']
    heading = 2
    for difference, positive, negative in [(initial['goal'][0]-initial['origin'][0], 2, 0),
                                            (initial['goal'][1]-initial['origin'][1], 1, 3)]:
        if not difference:
            continue
        target = positive if difference > 0 else negative
        while heading != target:
            commands.append('turn_right()')
            heading = (heading + 1) % 4
        commands.append(f'move({abs(difference)})')
    snapshots = execute(rows, columns, 42, commands)
    assert snapshots[1]['position'] == initial['position'] and not snapshots[1]['ok']
    assert snapshots[-1]['complete'] and snapshots[-1]['distance'] == initial['minimum']
    stopped = execute(rows, columns, 42, ['stop()', 'move(1)'])
    assert stopped[-1]['stopped'] and stopped[-1]['position'] == initial['position']

source = Path(__file__).resolve().parents[1] / 'interface' / 'server.py'
spec = importlib.util.spec_from_file_location('robot_interface_server', source)
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
module.ENGINE = engine
module.Handler.log_message = lambda *args: None
server = module.ThreadingHTTPServer(('127.0.0.1', 0), functools.partial(module.Handler, directory=str(module.ROOT)))
thread = threading.Thread(target=server.serve_forever, daemon=True)
thread.start()
base = f'http://127.0.0.1:{server.server_port}'
def request(data):
    req = Request(base + '/api/state', data=json.dumps(data).encode(), headers={'Content-Type': 'application/json'})
    return json.load(urlopen(req, timeout=5))
try:
    for dimension in (3, 30):
        data = {'rows': dimension, 'columns': dimension, 'seed': 42, 'commands': []}
        initial = request(data)
        data['commands'] = ['turn_left()', 'move(1)']
        after = request(data)
        assert after['heading'] == 1 and after['distance'] == 1
        assert after['position'] == [initial['position'][0], initial['position'][1]+1]
    try:
        request({'rows': 31, 'columns': 3, 'seed': 42})
        raise AssertionError('invalid dimensions accepted')
    except HTTPError as error:
        assert error.code == 400
    assert b'CONSOLE BD-1' in urlopen(base + '/interface/').read()
finally:
    server.shutdown()
    server.server_close()
print('bridge C++ e HTTP: grades 3x3, 30x30, retangulares, comandos e chegada passaram')
