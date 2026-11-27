#pragma once

#include <Arduino.h>

const char CONTROL_PAGE[] PROGMEM = R"HTML(
<!doctype html>
<html lang="pt-br">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1">
<title>Controle do robo</title>
<style>
  * { box-sizing: border-box; }
  body { margin: 0; background: #101725; color: #edf4ff; font: 16px system-ui, sans-serif;
         min-height: 100dvh; display: flex; flex-direction: column; align-items: center;
         justify-content: center; padding: 16px; }
  h1 { font-size: 1.3rem; margin: 0 0 4px; }
  #status { color: #ffcc70; margin: 0 0 16px; }
  .controller { width: min(100%, 800px); display: flex; align-items: center;
                justify-content: space-around; gap: 12px; flex-wrap: wrap; }
  .stick { position: relative; width: min(32vw, 170px); height: min(32vw, 170px);
           min-width: 115px; min-height: 115px; border-radius: 50%; background: #29364b;
           border: 3px solid #556b88; touch-action: none; user-select: none; }
  .knob { position: absolute; width: 40%; height: 40%; left: 30%; top: 30%;
          border-radius: 50%; background: #8ca5c5; pointer-events: none; }
  .actions { display: grid; grid-template-columns: repeat(3, 48px);
             grid-template-rows: repeat(3, 48px); gap: 5px; }
  button { border: 0; border-radius: 50%; color: white; font-weight: bold; font-size: 18px;
           background: #40526c; touch-action: none; user-select: none; }
  button.pressed { background: #31826e; }
  .y { grid-area: 1 / 2; } .x { grid-area: 2 / 1; }
  .b { grid-area: 2 / 3; } .a { grid-area: 3 / 2; }
  .hint { color: #9eafc5; text-align: center; font-size: .85rem; }
</style>
</head>
<body>
<h1>Controle do robo</h1>
<p id="status">Conectando...</p>
<div class="controller">
  <div class="stick" id="left" aria-label="Analogico esquerdo"><div class="knob"></div></div>
  <div class="stick" id="right" aria-label="Analogico direito"><div class="knob"></div></div>
  <div class="actions">
    <button class="y" data-bit="8">Y</button><button class="x" data-bit="4">X</button>
    <button class="b" data-bit="2">B</button><button class="a" data-bit="1">A</button>
  </div>
</div>
<p class="hint">Use os dois analogicos e os botoes. Solte para parar.</p>
<script>
(() => {
  const status = document.getElementById('status');
  const axes = { left: [0, 0], right: [0, 0] };
  let buttons = 0, socket, retry;
  const sticks = [];
  function send() {
    if (socket && socket.readyState === WebSocket.OPEN)
      socket.send([...axes.left, ...axes.right, buttons].join(','));
  }
  function reset() {
    sticks.forEach(s => s.reset(false));
    document.querySelectorAll('button').forEach(b => {
      b.resetPointer();
      b.classList.remove('pressed');
    });
    buttons = 0;
    send();
  }
  function connect() {
    status.textContent = 'Conectando...';
    socket = new WebSocket('ws://' + location.hostname + ':81/');
    socket.onopen = () => { status.textContent = 'Conectado'; reset(); };
    socket.onclose = () => {
      reset();
      status.textContent = 'Desconectado. Tentando novamente...';
      clearTimeout(retry);
      retry = setTimeout(connect, 1000);
    };
    socket.onerror = () => socket.close();
  }
  for (const id of ['left', 'right']) {
    const el = document.getElementById(id), knob = el.firstElementChild;
    let pointer = null;
    function update(e) {
      const r = el.getBoundingClientRect();
      let x = (e.clientX - (r.left + r.width / 2)) / (r.width / 2);
      let y = (e.clientY - (r.top + r.height / 2)) / (r.height / 2);
      const distance = Math.hypot(x, y);
      if (distance > 1) { x /= distance; y /= distance; }
      axes[id] = [Math.round(x * 100), Math.round(-y * 100)];
      knob.style.transform = `translate(${x * 75}%, ${y * 75}%)`;
      send();
    }
    function release(notify = true) {
      pointer = null;
      axes[id] = [0, 0];
      knob.style.transform = '';
      if (notify) send();
    }
    sticks.push({ reset: release });
    el.addEventListener('pointerdown', e => {
      if (pointer !== null) return;
      pointer = e.pointerId;
      el.setPointerCapture(pointer);
      update(e);
    });
    el.addEventListener('pointermove', e => { if (pointer === e.pointerId) update(e); });
    for (const event of ['pointerup', 'pointercancel', 'lostpointercapture'])
      el.addEventListener(event, e => { if (pointer === e.pointerId) release(); });
  }
  document.querySelectorAll('button').forEach(el => {
    const bit = Number(el.dataset.bit);
    let pointer = null;
    el.addEventListener('pointerdown', e => {
      if (pointer !== null) return;
      pointer = e.pointerId;
      el.setPointerCapture(pointer);
      buttons |= bit;
      el.classList.add('pressed');
      send();
    });
    for (const event of ['pointerup', 'pointercancel', 'lostpointercapture'])
      el.addEventListener(event, e => {
        if (pointer !== e.pointerId) return;
        pointer = null;
        buttons &= ~bit;
        el.classList.remove('pressed');
        send();
      });
    el.resetPointer = () => { pointer = null; };
  });
  window.addEventListener('blur', reset);
  document.addEventListener('visibilitychange', () => { if (document.hidden) reset(); });
  setInterval(send, 50);
  connect();
})();
</script>
</body>
</html>
)HTML";
