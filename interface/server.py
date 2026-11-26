"""Local UI bridge. All robot state and actions are calculated by the C++ executable."""
import argparse
import functools
import json
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
ENGINE = ROOT / 'build' / ('r2d2-robot-api.exe' if sys.platform == 'win32' else 'r2d2-robot-api')


class Handler(SimpleHTTPRequestHandler):
    def do_POST(self):
        if self.path != '/api/state':
            self.send_error(404)
            return
        # Only same-origin local requests may invoke the engine.
        if self.headers.get('Origin') not in (None, f'http://{self.headers.get("Host")}'):
            self.send_error(403)
            return
        try:
            length = int(self.headers.get('Content-Length', '0'))
            if not 0 < length <= 65536:
                raise ValueError('Requisicao muito grande ou vazia.')
            data = json.loads(self.rfile.read(length))
            if not isinstance(data, dict):
                raise ValueError('Configuracao invalida.')
            rows, columns, seed = data.get('rows'), data.get('columns'), data.get('seed')
            if any(type(v) is not int or not 3 <= v <= 30 for v in (rows, columns)):
                raise ValueError('Linhas e colunas devem estar entre 3 e 30.')
            if type(seed) is not int or not 0 <= seed <= 4294967295:
                raise ValueError('Semente invalida.')
            commands = data.get('commands', [])
            if (not isinstance(commands, list) or len(commands) > 256 or
                any(not isinstance(c, str) or len(c) > 128 or '\n' in c or '\r' in c for c in commands)):
                raise ValueError('Limite de 256 comandos, com ate 128 caracteres por linha.')
            result = subprocess.run([str(ENGINE), str(rows), str(columns), str(seed)],
                                    input=''.join(c + '\n' for c in commands),
                                    capture_output=True, text=True, timeout=5)
            if result.returncode:
                raise RuntimeError('O motor C++ nao conseguiu executar o cenario.')
            state = json.loads(result.stdout.splitlines()[-1])
            self.reply(200, state)
        except (ValueError, json.JSONDecodeError) as error:
            self.reply(400, {'error': str(error)})
        except (OSError, RuntimeError, subprocess.TimeoutExpired):
            self.reply(503, {'error': 'Motor C++ indisponivel. Compile o projeto e tente novamente.'})

    def reply(self, status, value):
        body = json.dumps(value).encode('utf-8')
        self.send_response(status)
        self.send_header('Content-Type', 'application/json; charset=utf-8')
        self.send_header('Cache-Control', 'no-store')
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--port', type=int, default=8765)
    args = parser.parse_args()
    if not ENGINE.is_file():
        raise SystemExit(f'Compile o projeto primeiro: {ENGINE}')
    handler = functools.partial(Handler, directory=str(ROOT))
    print(f'Interface: http://127.0.0.1:{args.port}/interface/', flush=True)
    ThreadingHTTPServer(('127.0.0.1', args.port), handler).serve_forever()
