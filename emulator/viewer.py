#!/usr/bin/env python3
"""Ecran et commandes de l'emulateur dans le navigateur. Usage : viewer.py DOSSIER_TMP_DU_CHROOT [PORT]"""
import os, re, struct, sys, zlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
TMP = sys.argv[1]; PORT = int(sys.argv[2]) if len(sys.argv) > 2 else 8368
W, H = int(os.environ.get('EMU_W', 800)), int(os.environ.get('EMU_H', 480))
PAGE = '''<!doctype html><meta charset=utf-8><title>BR551</title><style>
body{margin:0;background:#1b1d21;color:#ccc;font:14px system-ui;display:flex;flex-direction:column;align-items:center;gap:12px;padding:16px}
img{display:block;width:100%;aspect-ratio:1434/793;background:#000;border-radius:6px;touch-action:none}button{background:#30343b;color:#eee;border:0;border-radius:6px;padding:8px 12px;font:inherit;cursor:pointer}
div{display:flex;flex-wrap:wrap;gap:8px;justify-content:center;max-width:1024px}</style>
<p id=b style="position:relative;margin:0;width:min(100%,1024px);touch-action:none"><img id=s draggable=false alt="ecran de la box"><svg id=m viewBox="0 0 1024 600" preserveAspectRatio=none style="position:absolute;inset:0;width:100%;height:100%;pointer-events:none"><path fill=#101113 fill-rule=evenodd d="M0 0H1024V600H0ZM46 300a466 496 0 1 0 932 0a466 496 0 1 0 -932 0Z"/></svg></p>
<div><button data-c="knob 0">&#8634; molette</button><button data-c="knob 4">appui</button><button data-c="knob 1">molette &#8635;</button><button data-c="knob 3">retour</button><button data-c="knob 2">accueil</button><button data-c="knob 5">menu</button></div>
<div><button data-c="open setup">r&eacute;glages d'origine</button><button data-c="recul 34 1f1f1f1f 1f1f1f1f">recul, libre</button><button data-c="recul 56 1f1f1f1f 1f0c0200">recul, obstacle</button><button data-c="recul">fin du recul</button><button id=rond>cadran rond</button><button id=car>simuler la voiture</button></div>
<div>Clavier : fl&egrave;ches haut/bas = molette, gauche/droite, Entr&eacute;e, &Eacute;chap = retour, D&eacute;but = accueil. Clic et glisser = tactile.</div>
<script>
const s=document.getElementById('s'),send=c=>fetch('/c',{method:'POST',body:c});let n=0;
const next=()=>{s.src='/f?'+n++};s.onload=()=>setTimeout(next,60);s.onerror=()=>setTimeout(next,500);next();
document.querySelectorAll('[data-c]').forEach(b=>b.onclick=()=>{send(b.dataset.c);b.blur()});
const K={ArrowUp:0,ArrowDown:1,Enter:4,Escape:3,Home:2,ArrowLeft:6,ArrowRight:7,m:5};
onkeydown=e=>{if(e.key in K){e.preventDefault();send('knob '+K[e.key])}};
const at=e=>{const r=s.getBoundingClientRect();return [Math.round((e.clientX-r.left)*%W%/r.width),Math.round((e.clientY-r.top)*%H%/r.height)]};let d;
s.onpointerdown=e=>{d=at(e);s.setPointerCapture(e.pointerId)};s.onpointerup=e=>{const u=at(e);send(Math.hypot(u[0]-d[0],u[1]-d[1])<12?'tap '+d.join(' '):'swipe '+d.concat(u).join(' '))};
rond.onclick=()=>{m.style.display=m.style.display?'':'none'};let t,i=0;car.onclick=()=>{if(t){clearInterval(t);t=0;return}t=setInterval(()=>{i++;const v=(1+Math.sin(i/20))/2,r=Math.round((900+v*3500)*4),k=Math.round(v*110*10);
const h=x=>(x&255).toString(16).padStart(2,'0'),c=(id,b)=>send('can '+id+' '+b.map(h).join(''));
c('0AA',[0,0,0,0,r,r>>8,0,0]);c('1A0',[k,k>>8,0,0,0,0,0,0]);if(i%10==1){c('1D0',[138,0,0,0,0,0,0,0]);c('2CA',[95,0,0,0,0,0,0,0]);c('3B4',[0xBE,0xF3,0,0,0,0,0,0]);c('330',[0x7A,0x5A,0,32,0,0,0xA0,0x19])}},200)};
</script>'''.replace('%W%', str(W)).replace('%H%', str(H)).encode()

def png():
    with open(f'{TMP}/fb0.raw', 'rb') as f: b = f.read(W * H * 4)
    b = b.ljust(W * H * 4, b'\0')
    rgb = bytearray(W * H * 3); rgb[0::3], rgb[1::3], rgb[2::3] = b[2::4], b[1::4], b[0::4]
    raw = b''.join(b'\0' + rgb[y * W * 3:(y + 1) * W * 3] for y in range(H))
    chunk = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    return b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>2I5B', W, H, 8, 2, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw, 1)) + chunk(b'IEND', b'')

def fifo(name, text):
    try: fd = os.open(f'{TMP}/{name}', os.O_WRONLY | os.O_NONBLOCK)
    except OSError: return                                  # le firmware demarre encore
    try: os.write(fd, text.encode() + b'\n')
    finally: os.close(fd)

def command(c):
    m = re.fullmatch(r'can ([0-9a-fA-F]{1,3}) ([0-9a-fA-F]{16})', c)
    if m:
        d = struct.unpack('>2i', bytes.fromhex(m[2])); fifo('ctl', f'mcu 31 {int(m[1], 16)} 0 {d[0]} {d[1]}')
    elif re.fullmatch(r'(knob|tap|swipe|open|recul|lang|tree)[ \w]*', c): fifo('in', c)

class Handler(BaseHTTPRequestHandler):
    def reply(self, body, kind):
        self.send_response(200); self.send_header('Content-Type', kind); self.send_header('Content-Length', str(len(body)))
        self.send_header('Cache-Control', 'no-store'); self.end_headers(); self.wfile.write(body)
    def do_GET(self):
        if not self.path.startswith('/f'): return self.reply(PAGE, 'text/html')
        try: self.reply(png(), 'image/png')
        except FileNotFoundError: self.send_error(503)
    def do_POST(self):
        command(self.rfile.read(min(int(self.headers.get('Content-Length', 0)), 200)).decode('ascii', 'ignore').strip()); self.reply(b'', 'text/plain')
    def log_message(self, *a): pass

if __name__ == '__main__':
    print(f'Ouvrir http://localhost:{PORT}  (Ctrl+C pour quitter)', flush=True)
    try: ThreadingHTTPServer(('127.0.0.1', PORT), Handler).serve_forever()
    except KeyboardInterrupt: pass
