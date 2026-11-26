const $ = id => document.getElementById(id);
let state, config, commands = [], active = false, busy = false;
const headingNames = ['Norte ↑', 'Leste →', 'Sul ↓', 'Oeste ←'];
const arrows = ['↑', '→', '↓', '←'];
function log(text, type = 'system') {
  const p = document.createElement('p'); p.className = type; p.textContent = text;
  $('log').append(p); $('log').scrollTop = $('log').scrollHeight;
}
function speak(title, message) {
  $('bd-title').textContent = title; $('bd-message').textContent = message;
  if (!matchMedia('(prefers-reduced-motion: reduce)').matches)
    $('terminal').querySelector(active ? '.bd-head' : '.console-logo').animate(
      [{translate:'0 0'}, {translate:'0 -3px'}, {translate:'0 0'}], {duration:450});
}
function fields() { return {rows:Number($('rows').value), columns:Number($('columns').value), seed:Number($('seed').value)}; }
function valid(c) {
  return Number.isInteger(c.rows) && Number.isInteger(c.columns) && c.rows >= 3 && c.rows <= 30 && c.columns >= 3 && c.columns <= 30 && Number.isInteger(c.seed) && c.seed >= 0 && c.seed <= 4294967295;
}
function dirty() { const c=fields(); return !config || Object.keys(c).some(k=>c[k]!==config[k]); }
function controls() {
  $('command').disabled = $('send').disabled = busy;
  $('generate').disabled = $('random').disabled = busy || active;
  $('start').disabled = busy || !state || active || dirty();
  for (const id of ['rows','columns','seed']) $(id).disabled=busy || active;
  $('setup-caption').textContent=dirty() ? 'Gere o cenário para aplicar as novas dimensões.' : 'Nave pronta. Inicie pelo botão ou digite start().';
}
async function request(c, history) {
  const response=await fetch('/api/state',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({...c,commands:history})});
  const value=await response.json(); if(!response.ok) throw new Error(value.error || 'Falha na comunicação.'); return value;
}
function guide() {
  const actions=active ? (state?.complete || state?.stopped ? [['new()', 'Preparar outra missão']] : [
    ['move(1)', 'Avançar uma célula'], ['turn_left()', 'Girar à esquerda'], ['turn_right()', 'Girar à direita'],
    ['front_clear()', 'Consultar sensor'], ['orientation()', 'Consultar orientação'], ['new()', 'Voltar à criação']
  ]) : [['lines(10)', 'Definir linhas'], ['columns(10)', 'Definir colunas'], ['create()', 'Gerar o cenário'], ['start()', 'Iniciar a missão']];
  $('guide-title').textContent=active?'COMANDOS DA MISSÃO':'CRIAÇÃO DO CENÁRIO'; $('guide-actions').replaceChildren();
  for(const [command, description] of actions) {
    const button=document.createElement('button'), code=document.createElement('code'), label=document.createElement('small');
    button.type='button'; code.textContent=command; label.textContent=description; button.append(code,label);
    button.onclick=()=>{if(busy)return; $('command').value=command; $('command').focus();};
    $('guide-actions').append(button);
  }
}
function draw() {
  $('position').textContent=`L${state.position[0]} · C${state.position[1]}`;
  $('heading').textContent=headingNames[state.heading]; $('distance').textContent=`${state.distance} células`;
  $('minimum').textContent=`${state.minimum} células`; $('map-tag').textContent=`SETOR ${state.rows} × ${state.columns}`;
  $('result').hidden=!state.complete;
  const grid=$('grid'); grid.replaceChildren(); grid.style.gridTemplateColumns=`repeat(${state.columns},1fr)`; grid.style.gridTemplateRows=`repeat(${state.rows},1fr)`;
  const font=Math.min(8, 145/Math.max(state.rows,state.columns));
  for(let r=1;r<=state.rows;r++)for(let c=1;c<=state.columns;c++) {
    const cell=document.createElement('div'); cell.className='cell'; cell.title=`Linha ${r}, coluna ${c}`;
    let marker=''; if(r===state.origin[0]&&c===state.origin[1]){cell.classList.add('origin');marker='A';}
    if(r===state.goal[0]&&c===state.goal[1]){cell.classList.add('goal');marker='X';}
    if(r===state.position[0]&&c===state.position[1]){cell.classList.add('robot');marker=state.rows>18?'R':`R${arrows[state.heading]}`;}
    if(marker){const span=document.createElement('span');span.className='marker';span.style.fontSize=`${font}px`;span.textContent=marker;cell.append(span);} grid.append(cell);
  }
  grid.setAttribute('aria-label',`Mapa ${state.rows} por ${state.columns}. Robô em ${state.position}. Destino em ${state.goal}. Orientação ${headingNames[state.heading]}.`);
  controls(); guide();
}
async function generate(quiet=false) {
  if(busy)return;
  const next=fields(); if(!valid(next)){speak('Vamos ajustar o cenário.', 'Use linhas e colunas de 3 a 30 e uma semente inteira de 0 a 4294967295.');return;}
  busy=true; controls();
  try {
    const nextState=await request(next, []); state=nextState; config=next; commands=[]; active=false;
    $('stage').classList.remove('playing'); $('terminal').classList.remove('mission-active');
    $('log').replaceChildren(); draw();
    speak(quiet?'Vamos preparar a nave?':`Nave ${state.rows} × ${state.columns} pronta.`, quiet?'Defina lines e columns aqui no console, ou use os campos no game. Depois, create() e start().':'Você pode ajustar as dimensões ou iniciar a missão com start().');
  } catch(error){speak('Não consegui preparar a nave.', error.message);log(error.message,'error');}
  finally{busy=false;controls();}
}
function startMission() {
  if(busy)return;
  if(!state || dirty()){speak('Primeiro, vamos criar a nave.', 'Digite create() para aplicar as dimensões antes de iniciar.');return;}
  if(active){speak('A missão já está em andamento.', 'Use os comandos de movimento ou new() para criar outra missão.');return;}
  active=true; $('stage').classList.add('playing'); $('terminal').classList.add('mission-active');
  draw(); speak('Estou acompanhando você.', 'Começamos olhando para o sul. Avance com move(n), ou gire antes de seguir.'); $('command').focus();
}
async function dispatch(command) {
  if(busy)return;
  log(`› ${command}`,'cmd');
  const text=command.trim().replace(/;$/, '').trim();
  if(text==='new()'){await generate();return;}
  if(text==='ajuda'||text==='help') {speak(active?'Vamos seguir para o destino.':'Vamos criar sua nave.', active?'move(n), turn_left(), turn_right(), front_clear(), orientation(). Para recomeçar: new().':'lines(10), columns(10), seed(42), create(), start(). Você também pode usar create(3,3).'); return;}
  const setting=text.match(/^(lines|rows|columns|seed)\s*(?:\(\s*(\d+)\s*\)|=\s*(\d+))$/);
  const dimensions=text.match(/^create\(\s*(\d+)\s*,\s*(\d+)\s*\)$/);
  if(setting || dimensions || text==='create()' || text==='generate()') {
    if(active){speak('Vamos terminar esta etapa primeiro.', 'Digite new() para voltar à criação do cenário.');return;}
    if(setting) {
      const id={lines:'rows',rows:'rows',columns:'columns',seed:'seed'}[setting[1]], value=Number(setting[2]??setting[3]);
      const max=id==='seed'?4294967295:30, min=id==='seed'?0:3;
      if(!Number.isSafeInteger(value)||value<min||value>max){speak('Esse valor está fora da faixa.', `${setting[1]} deve ficar entre ${min} e ${max}.`);return;}
      $(id).value=value; controls(); speak('Configuração recebida.', `${setting[1]} = ${value}. Digite create() para gerar a nave.`);return;
    }
    if(dimensions){$('rows').value=Number(dimensions[1]);$('columns').value=Number(dimensions[2]);}
    await generate();return;
  }
  if(text==='start()'){startMission();return;}
  if(!active){speak('Estamos preparando o cenário.', 'Defina lines e columns, depois use create() e start() para liberar os movimentos.');return;}
  if(commands.length>=256){speak('Vamos abrir outra missão?', 'Atingimos o limite de comandos. Digite new().');return;}
  busy=true;controls();
  try {
    const history=[...commands,command];state=await request(config,history);commands=history;
    log(state.message,state.ok?(state.complete?'success':'system'):'error');draw();
    if(state.complete)speak('Chegamos ao destino!', `${state.distance} células percorridas. Digite new() quando quiser outra missão.`);
    else if(state.stopped)speak('Tentativa encerrada.', 'Digite new() para preparar outra missão.');
    else if(!state.ok)speak('Vamos ajustar esse comando.',state.message);
    else if(text==='orientation()')speak('Essa é a nossa orientação.', headingNames[state.heading]);
    else if(text==='front_clear()')speak('Sensor consultado.',state.message==='true'?'O caminho à frente está livre.':'A próxima célula está fora do mapa. Gire para continuar.');
    else speak('Comando executado.',state.message);
  } catch(error){log(error.message,'error');speak('Não recebi a resposta.',error.message);}
  finally{busy=false;controls();}
}
$('generate').onclick=()=>generate();
$('random').onclick=()=>{if(busy||active)return;$('seed').value=crypto.getRandomValues(new Uint32Array(1))[0];generate();};
$('start').onclick=startMission;
for(const id of ['rows','columns','seed']) $(id).addEventListener('input',controls);
$('command-form').onsubmit=async event=>{
  event.preventDefault(); const command=$('command').value.trim(); if(!command||busy)return;
  $('command').value=''; await dispatch(command); if(!busy)$('command').focus();
};
controls();guide();generate(true);
