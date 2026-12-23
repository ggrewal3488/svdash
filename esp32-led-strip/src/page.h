#pragma once

// The control page. Self-contained, so it also works on the hotspot.
constexpr char PAGE_HTML[] = R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>LED strip</title>
<link rel="icon" href="data:,">
<style>
:root{color-scheme:dark;--c:#ff8c28}
*{box-sizing:border-box}
body{margin:0 auto;max-width:460px;padding:24px 20px;background:#141416;color:#eee;font:17px system-ui,sans-serif}
header{display:flex;align-items:center;justify-content:space-between;margin-bottom:24px}
h1{font-size:24px;margin:0}
h2,label{display:block;font-size:15px;font-weight:600;color:#aaa;margin:26px 0 10px}
button{font:inherit;color:#eee;background:#29292d;border:2px solid transparent;border-radius:12px;min-height:50px;padding:0 18px}
button[aria-pressed=true]{border-color:var(--c);background:#36363c}
button:focus-visible,input:focus-visible{outline:3px solid #7ab8ff;outline-offset:2px}
.modes{display:grid;grid-template-columns:1fr 1fr;gap:10px}
label{display:flex;justify-content:space-between}
input[type=range]{width:100%;height:36px;margin:0;accent-color:var(--c)}
input[type=color]{width:100%;height:60px;padding:4px;border:0;border-radius:12px;background:#29292d}
#msg{min-height:24px;margin-top:22px;color:#ffb4a8}
</style>
</head>
<body>
<header><h1>LED strip</h1><button id="power" aria-pressed="false">Off</button></header>
<h2>Mode</h2>
<div class="modes" id="modes"></div>
<label for="color">Colour</label>
<input type="color" id="color">
<label for="bright">Brightness <span id="brightV"></span></label>
<input type="range" id="bright" min="0" max="255">
<label for="speed">Speed <span id="speedV"></span></label>
<input type="range" id="speed" min="1" max="255">
<div id="msg" role="status"></div>
<script>
const $ = id => document.getElementById(id);
const pending = new Map();  // Latest unsent value of each command
let busy = false, touched = 0, state = null;

for (const m of ['solid', 'rainbow', 'breathe', 'chase', 'fire']) {
  const b = document.createElement('button');
  b.textContent = m[0].toUpperCase() + m.slice(1);
  b.dataset.mode = m;
  b.onclick = () => send('mode', m);
  $('modes').append(b);
}

function show(s) {
  state = s;
  $('power').textContent = s.power ? 'On' : 'Off';
  $('power').setAttribute('aria-pressed', s.power);
  for (const b of $('modes').children) b.setAttribute('aria-pressed', b.dataset.mode === s.mode);
  document.documentElement.style.setProperty('--c', '#' + s.color);
  if (Date.now() - touched < 1500) return;  // Don't move a control in use
  $('color').value = '#' + s.color;
  for (const k of ['bright', 'speed']) $(k).value = $(k + 'V').textContent = s[k];
}

async function request(url, options) {
  const r = await fetch(url, {...options, signal: AbortSignal.timeout(4000)});
  if (!r.ok) throw new Error(await r.text());
  show(await r.json());
  $('msg').textContent = '';
}

async function send(name, value) {
  touched = Date.now();
  pending.set(name, value);
  if (busy) return;
  busy = true;
  try {
    while (pending.size) {
      const [k, v] = pending.entries().next().value;
      pending.delete(k);
      await request('/api/command', {method: 'POST', headers: {'Content-Type': 'text/plain'},
        body: k === 'power' ? v : k + ' ' + v});
    }
  } catch (e) {
    pending.clear();
    touched = 0;
    $('msg').textContent = "Can't reach the LED strip. Check your Wi-Fi.";
  }
  busy = false;
}

$('power').onclick = () => send('power', state && state.power ? 'off' : 'on');
for (const k of ['bright', 'speed']) $(k).oninput = e => {
  $(k + 'V').textContent = e.target.value;
  send(k, e.target.value);
};
$('color').oninput = e => {
  if (state && (state.mode === 'rainbow' || state.mode === 'fire')) send('mode', 'solid');
  send('color', e.target.value.slice(1));
};

async function poll() {
  if (!busy && !document.hidden) {
    try { await request('/api/state'); }
    catch (e) { $('msg').textContent = "Can't reach the LED strip. Check your Wi-Fi."; }
  }
  setTimeout(poll, 3000);
}
poll();
</script>
</body>
</html>
)HTML";
