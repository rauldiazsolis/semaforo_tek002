#pragma once

#include <pgmspace.h>

static const char PAGINA_WEB_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Semáforo TEK-002</title>
  <style>
    * { box-sizing: border-box; font-family: system-ui, sans-serif; }
    body { margin: 0; padding: 16px; background: #121417; color: #f0f2f5; display: flex; justify-content: center; }
    .app { width: 100%; max-width: 400px; display: flex; flex-direction: column; gap: 16px; }
    .card { background: #1c2026; border-radius: 12px; padding: 16px; box-shadow: 0 2px 8px rgba(0,0,0,.35); }
    h1 { margin: 0 0 8px; font-size: 1.25rem; text-align: center; }
    .meta { display: flex; justify-content: space-between; font-size: .85rem; color: #9aa4b2; margin-bottom: 12px; }
    .semaforo { display: flex; flex-direction: column; align-items: center; gap: 12px; background: #0d0f12; padding: 16px; border-radius: 16px; width: 96px; margin: 0 auto 12px; }
    .luz { width: 52px; height: 52px; border-radius: 50%; background: #2a2f37; opacity: .25; transition: .15s; }
    .luz.rojo.on { background: #ff3b30; opacity: 1; box-shadow: 0 0 18px #ff3b30; }
    .luz.amarillo.on { background: #ffcc00; opacity: 1; box-shadow: 0 0 18px #ffcc00; }
    .luz.amarillo.blink { background: #ffcc00; opacity: 1; box-shadow: 0 0 18px #ffcc00; animation: blink 1s steps(1, end) infinite; }
    @keyframes blink { 0%, 49% { opacity: 1; } 50%, 100% { opacity: .25; } }
    .luz.verde.on { background: #34c759; opacity: 1; box-shadow: 0 0 18px #34c759; }
    .grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 8px; }
    button { border: 0; border-radius: 8px; padding: 10px; font-weight: 600; cursor: pointer; background: #2d333b; color: #fff; }
    button:active { transform: scale(.98); }
    .btn-next { grid-column: span 2; background: #2f81f7; }
    .btn-r { background: #b42318; }
    .btn-a { background: #b54708; }
    .btn-v { background: #027a48; }
    .btn-n { background: #9a6700; }
    label { display: block; font-size: .85rem; color: #9aa4b2; margin-top: 8px; }
    input { width: 100%; margin-top: 4px; padding: 8px; border-radius: 6px; border: 1px solid #30363d; background: #0d1117; color: #fff; }
    .msg { font-size: .85rem; margin-top: 8px; min-height: 1.1em; text-align: center; color: #7ee787; }
    .msg.err { color: #ff7b72; }
  </style>
</head>
<body>
  <div class="app">
    <div class="card">
      <h1>Semáforo TEK-002</h1>
      <div class="meta">
        <span>Modo: <strong id="modo">-</strong></span>
        <span>WiFi: <strong id="wifi">-</strong></span>
      </div>
      <div class="semaforo">
        <div id="l-ROJO" class="luz rojo"></div>
        <div id="l-AMARILLO" class="luz amarillo"></div>
        <div id="l-VERDE" class="luz verde"></div>
      </div>
      <div class="grid">
        <button class="btn-next" onclick="enviarCmd('NEXT')">Siguiente (NEXT)</button>
        <button class="btn-r" onclick="enviarCmd('SET:ROJO')">Rojo</button>
        <button class="btn-a" onclick="enviarCmd('SET:AMARILLO')">Amarillo</button>
        <button class="btn-v" onclick="enviarCmd('SET:VERDE')">Verde</button>
        <button class="btn-n" onclick="enviarCmd('SET:NOCTURNO')">Nocturno</button>
        <button onclick="enviarCmd('AUTO:1')">Auto ON</button>
        <button onclick="enviarCmd('AUTO:0')">Auto OFF</button>
      </div>
    </div>

    <div class="card">
      <h1>Configuración</h1>
      <form onsubmit="guardarConfig(event)">
        <label>Tiempo Rojo (ms)<input id="c-rojo" type="number" min="100" required></label>
        <label>Tiempo Amarillo (ms)<input id="c-amarillo" type="number" min="100" required></label>
        <label>Tiempo Verde (ms)<input id="c-verde" type="number" min="100" required></label>
        <label>WiFi SSID (opcional)<input id="c-ssid" type="text" maxlength="32" placeholder="Dejar vacío para mantener"></label>
        <label>WiFi Password (opcional)<input id="c-pass" type="password" maxlength="64" placeholder="Nueva contraseña"></label>
        <button type="submit" class="btn-next" style="margin-top:12px;width:100%">Guardar Configuración</button>
      </form>
      <div id="msg" class="msg"></div>
    </div>
  </div>

  <script>
    function mostrarMsg(txt, err) {
      const el = document.getElementById('msg');
      el.textContent = txt;
      el.className = err ? 'msg err' : 'msg';
    }

    function aplicarEstado(d) {
      ['ROJO', 'AMARILLO', 'VERDE'].forEach(c => {
        document.getElementById('l-' + c).classList.toggle('on', d.estado === c);
      });
      document.getElementById('l-AMARILLO').classList.toggle('blink', d.estado === 'NOCTURNO');
      document.getElementById('modo').textContent = d.modoAuto ? 'AUTO' : 'MANUAL';
      document.getElementById('wifi').textContent = d.wifi;
    }

    async function actualizarEstado() {
      try {
        const res = await fetch('/api/estado');
        aplicarEstado(await res.json());
      } catch (e) {}
    }

    async function cargarConfig() {
      try {
        const res = await fetch('/api/config');
        const c = await res.json();
        document.getElementById('c-rojo').value = c.rojo;
        document.getElementById('c-amarillo').value = c.amarillo;
        document.getElementById('c-verde').value = c.verde;
        document.getElementById('c-ssid').value = c.ssid || '';
      } catch (e) {}
    }

    async function enviarCmd(cmd) {
      try {
        const res = await fetch('/api/comando', {
          method: 'POST',
          headers: { 'Content-Type': 'text/plain' },
          body: cmd
        });
        if (!res.ok) throw new Error();
      } catch (e) {
        mostrarMsg('Error enviando comando', true);
      }
    }

    async function guardarConfig(ev) {
      ev.preventDefault();
      const params = new URLSearchParams();
      params.set('rojo', document.getElementById('c-rojo').value);
      params.set('amarillo', document.getElementById('c-amarillo').value);
      params.set('verde', document.getElementById('c-verde').value);
      const ssid = document.getElementById('c-ssid').value.trim();
      const pass = document.getElementById('c-pass').value;
      if (ssid) {
        params.set('ssid', ssid);
        params.set('password', pass);
      }
      try {
        const res = await fetch('/api/config', { method: 'POST', body: params });
        if (!res.ok) throw new Error();
        document.getElementById('c-pass').value = '';
        mostrarMsg('Configuración guardada', false);
        actualizarEstado();
      } catch (e) {
        mostrarMsg('Datos inválidos', true);
      }
    }

    cargarConfig();
    actualizarEstado();
    const es = new EventSource('http://' + location.hostname + ':81/eventos');
    es.onmessage = (ev) => {
      try { aplicarEstado(JSON.parse(ev.data)); } catch (e) {}
    };
  </script>
</body>
</html>
)rawliteral";

