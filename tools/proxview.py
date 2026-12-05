#!/usr/bin/env python3
"""Live view of the clock's proximity sensor (APDS9960), for finding out what it sees.

    python3 tools/proxview.py [--port /dev/cu.usbserial-110] [--http 43901]

Then open http://127.0.0.1:43901. The clock must be on USB running the
firmware; this asks it to stream ("Q prox <s> <preset>", twenty readings a
second) and draws the readings as they come. The buttons switch the sensor's
sensitivity preset (normal: the library's defaults; high and max: more gain,
LED boost and pulses; wide: high with the reflection off the case cancelled, the
theremin's default). "Theremin" makes the clock play the sensor on its buzzer
("Q theremin"): closer is higher, snapped to a pentatonic scale unless "Glide"
is on. Needs pyserial. Close it to give the serial port back.
"""
import argparse
import json
import queue
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

import serial

PRESETS = ('normal', 'wide', 'high', 'max')

PAGE = r"""<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<title>wakiepakie proximity</title>
<style>
  :root { color-scheme: light dark; --bg:#fafaf9; --fg:#1c1917; --mut:#78716c; --line:#e7e5e4;
          --accent:#2563eb; --warn:#dc2626; --base:#a8a29e; }
  @media (prefers-color-scheme: dark) { :root { --bg:#1c1917; --fg:#f5f5f4; --mut:#a8a29e; --line:#44403c;
          --accent:#60a5fa; --warn:#f87171; --base:#78716c; } }
  body { margin:0; font:15px/1.4 -apple-system, system-ui, sans-serif; background:var(--bg); color:var(--fg); }
  main { max-width:960px; margin:0 auto; padding:24px; }
  h1 { font-size:18px; margin:0 0 4px; }
  p.sub { margin:0 0 20px; color:var(--mut); }
  .row { display:flex; gap:12px; flex-wrap:wrap; margin-bottom:16px; }
  .stat { flex:1; min-width:120px; border:1px solid var(--line); border-radius:10px; padding:12px 14px; }
  .stat b { display:block; font-size:32px; font-variant-numeric:tabular-nums; line-height:1.1; }
  .stat span { color:var(--mut); font-size:13px; }
  .bar { height:18px; border-radius:9px; background:var(--line); overflow:hidden; margin:0 0 16px; }
  .bar div { height:100%; width:0; background:var(--accent); transition:width 50ms linear; }
  .bar div.near { background:var(--warn); }
  canvas { width:100%; height:320px; border:1px solid var(--line); border-radius:10px; display:block; }
  .controls { display:flex; gap:8px; align-items:center; margin:16px 0 0; flex-wrap:wrap; }
  button { font:inherit; padding:6px 14px; border-radius:8px; border:1px solid var(--line); background:transparent;
           color:var(--fg); cursor:pointer; }
  button.on { background:var(--fg); color:var(--bg); border-color:var(--fg); }
  .mut { color:var(--mut); font-size:13px; }
</style></head>
<body><main>
  <h1>Proximity sensor, live</h1>
  <p class="sub">What the clock's APDS9960 sees, twenty readings a second (0 = nothing, 255 = very close).
     Move a hand around the clock and watch where it climbs.</p>
  <div class="row">
    <div class="stat"><b id="now">–</b><span>now</span></div>
    <div class="stat"><b id="base">–</b><span>resting (last 10 s, low)</span></div>
    <div class="stat"><b id="delta">–</b><span>above resting</span></div>
    <div class="stat"><b id="peak">–</b><span>peak (since reset)</span></div>
    <div class="stat"><b id="note">–</b><span>theremin note</span></div>
  </div>
  <div class="bar"><div id="bar"></div></div>
  <canvas id="chart"></canvas>
  <div class="controls">
    <span class="mut">Sensitivity:</span>
    <button data-p="normal">Normal</button><button data-p="wide">Wide</button><button data-p="high">High</button><button data-p="max">Max</button>
    <button id="reset">Reset peak</button>
    <span class="mut" style="margin-left:12px">Buzzer:</span>
    <button id="theremin">Theremin</button><button id="glide">Glide</button>
    <span class="mut" id="status">connecting…</span>
  </div>
  <p class="mut">The dashed line is where touch-on-demand would wake the clock (resting + 12).</p>
</main>
<script>
const WINDOW_S = 20, MARGIN = 12;
const NAMES = {659:'E5',784:'G5',880:'A5',1047:'C6',1175:'D6',1319:'E6',1568:'G6',1760:'A6',2093:'C7',2349:'D7',2637:'E7'};
let theremin = false, glide = false;
let pts = [], peak = 0, preset = '';
const $ = id => document.getElementById(id);
const css = n => getComputedStyle(document.documentElement).getPropertyValue(n).trim();

function resting() {
  const t = performance.now() / 1000 - 10;
  const v = pts.filter(p => p.t > t).map(p => p.v).sort((a, b) => a - b);
  return v.length ? v[Math.floor(v.length * 0.1)] : 0;
}

function draw() {
  const c = $('chart'), r = c.getBoundingClientRect(), dpr = devicePixelRatio || 1;
  c.width = r.width * dpr; c.height = r.height * dpr;
  const g = c.getContext('2d'); g.scale(dpr, dpr);
  const w = r.width, h = r.height, pad = 28, now = performance.now() / 1000;
  const vis = pts.filter(p => p.t > now - WINDOW_S);
  const top = Math.max(64, ...vis.map(p => p.v + 8));
  const y = v => h - 8 - (v / top) * (h - 16), x = t => pad + (1 - (now - t) / WINDOW_S) * (w - pad - 8);
  g.font = '11px system-ui'; g.fillStyle = css('--mut'); g.strokeStyle = css('--line'); g.lineWidth = 1;
  for (let v = 0; v <= top; v += top > 128 ? 50 : 16) {
    g.beginPath(); g.moveTo(pad, y(v)); g.lineTo(w - 8, y(v)); g.stroke(); g.fillText(v, 2, y(v) + 4);
  }
  const b = resting();
  g.setLineDash([5, 4]); g.strokeStyle = css('--warn');
  g.beginPath(); g.moveTo(pad, y(b + MARGIN)); g.lineTo(w - 8, y(b + MARGIN)); g.stroke(); g.setLineDash([]);
  g.strokeStyle = css('--accent'); g.lineWidth = 2; g.beginPath();
  vis.forEach((p, i) => i ? g.lineTo(x(p.t), y(p.v)) : g.moveTo(x(p.t), y(p.v))); g.stroke();
  requestAnimationFrame(draw);
}

function show(v) {
  const b = resting(), d = v - b;
  peak = Math.max(peak, v);
  $('now').textContent = v; $('base').textContent = b; $('delta').textContent = (d > 0 ? '+' : '') + d;
  $('peak').textContent = peak;
  $('bar').style.width = (v / 255 * 100) + '%'; $('bar').classList.toggle('near', d >= MARGIN);
}

function setPreset(p) {
  preset = p; document.querySelectorAll('button[data-p]').forEach(b => b.classList.toggle('on', b.dataset.p === p));
}

const es = new EventSource('/events');
es.onmessage = e => {
  const m = JSON.parse(e.data);
  if (m.v !== undefined) { pts.push({ t: performance.now() / 1000, v: m.v }); show(m.v); $('status').textContent = 'live'; }
  if (m.preset) { setPreset(m.preset); pts = []; peak = 0; }
  if (m.status) $('status').textContent = m.status;
  if (m.hz !== undefined) $('note').textContent = m.hz ? (NAMES[m.hz] || m.hz + ' Hz') : '–';
  if (m.theremin !== undefined) { theremin = m.theremin; $('theremin').classList.toggle('on', theremin);
    if (!theremin) $('note').textContent = '–'; }
  const cut = performance.now() / 1000 - WINDOW_S - 2; while (pts.length && pts[0].t < cut) pts.shift();
};
es.onerror = () => $('status').textContent = 'disconnected';
document.querySelectorAll('button[data-p]').forEach(b => b.onclick = () => fetch('/preset?name=' + b.dataset.p, { method: 'POST' }));
$('reset').onclick = () => { peak = 0; };
$('theremin').onclick = () => fetch('/theremin?on=' + (theremin ? 0 : 1) + '&glide=' + (glide ? 1 : 0), { method: 'POST' });
$('glide').onclick = () => { glide = !glide; $('glide').classList.toggle('on', glide);
  if (theremin) fetch('/theremin?on=1&glide=' + (glide ? 1 : 0), { method: 'POST' }); };
requestAnimationFrame(draw);
</script></body></html>
"""


class Hub:
    """Reads the clock over serial and fans the readings out to the open pages."""

    def __init__(self, port):
        self.ser = serial.Serial(port, 115200, timeout=0.2)
        self.lock = threading.Lock()
        self.clients = []
        self.preset = 'normal'
        self.mode = 'stream'  # or 'theremin'
        self.glide = False
        self.theremin_at = 0
        threading.Thread(target=self.read_loop, daemon=True).start()
        self.start_stream()

    def send(self, msg):
        data = json.dumps(msg)
        with self.lock:
            for q in self.clients:
                q.put(data)

    def start_stream(self):
        was_theremin = self.mode == 'theremin'
        self.mode = 'stream'
        self.ser.write(b'\n')  # stops a stream that's running (any input does)
        if was_theremin:
            time.sleep(0.3)
            self.ser.write(b'Q theremin off\n')
        time.sleep(0.8)
        self.ser.write(f'Q prox 3600 {self.preset}\n'.encode())
        self.send({'theremin': False})

    def start_theremin(self):
        self.mode = 'theremin'
        self.theremin_at = time.time()
        self.ser.write(b'\n')  # stops the stream
        time.sleep(0.8)
        glide = ' smooth' if self.glide else ''
        self.ser.write(f'Q theremin {self.preset}{glide}\n'.encode())
        self.send({'theremin': True})

    def read_loop(self):
        buf = b''
        while True:
            buf += self.ser.read(256)
            while b'\n' in buf:
                line, buf = buf.split(b'\n', 1)
                line = line.decode(errors='replace').strip()
                if line.startswith('prox preset '):
                    self.send({'preset': line.split()[-1]})
                elif line.startswith('prox ') and len(line.split()) == 3:
                    try:
                        self.send({'v': int(line.split()[2])})
                    except ValueError:
                        pass
                elif line.startswith('theremin ') and line.split()[1].isdigit():
                    self.send({'hz': int(line.split()[1])})
                elif line == 'theremin ended' and self.mode == 'theremin' and time.time() - self.theremin_at > 3:
                    # Left on the clock (its back button): back to the plain stream.
                    self.send({'status': 'theremin closed on the clock'})
                    threading.Thread(target=self.start_stream, daemon=True).start()
                elif line == 'prox stream ended' and self.mode == 'stream':
                    # Ended by itself (time up, or a tap on the clock): back to the plain stream.
                    self.send({'status': 'restarting…'})
                    threading.Thread(target=self.start_stream, daemon=True).start()


def make_handler(hub):
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *a):
            pass

        def do_GET(self):
            if self.path == '/events':
                self.send_response(200)
                self.send_header('Content-Type', 'text/event-stream')
                self.send_header('Cache-Control', 'no-cache')
                self.end_headers()
                q = queue.Queue()
                with hub.lock:
                    hub.clients.append(q)
                q.put(json.dumps({'preset': hub.preset}))
                try:
                    while True:
                        self.wfile.write(f'data: {q.get()}\n\n'.encode())
                        self.wfile.flush()
                except (BrokenPipeError, ConnectionResetError):
                    pass
                finally:
                    with hub.lock:
                        hub.clients.remove(q)
                return
            body = PAGE.encode()
            self.send_response(200)
            self.send_header('Content-Type', 'text/html; charset=utf-8')
            self.send_header('Content-Length', str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def do_POST(self):
            u = urlparse(self.path)
            name = parse_qs(u.query).get('name', [''])[0]
            q = parse_qs(u.query)
            if u.path == '/preset' and name in PRESETS:
                hub.preset = name
                restart = hub.start_theremin if hub.mode == 'theremin' else hub.start_stream
                threading.Thread(target=restart, daemon=True).start()
                self.send_response(204)
            elif u.path == '/theremin':
                hub.glide = q.get('glide', ['0'])[0] == '1'
                on = q.get('on', ['0'])[0] == '1'
                threading.Thread(target=hub.start_theremin if on else hub.start_stream, daemon=True).start()
                self.send_response(204)
            else:
                self.send_response(404)
            self.end_headers()

    return Handler


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--port', default='/dev/cu.usbserial-110')
    ap.add_argument('--http', type=int, default=43901)
    args = ap.parse_args()
    hub = Hub(args.port)
    server = ThreadingHTTPServer(('127.0.0.1', args.http), make_handler(hub))
    print(f'proxview: http://127.0.0.1:{args.http} (serial {args.port})', flush=True)
    try:
        server.serve_forever()
    finally:
        hub.ser.write(b'\n')  # stop the stream


if __name__ == '__main__':
    main()
