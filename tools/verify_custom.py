#!/usr/bin/env python3
"""Relit un GEMINI_PACK construit : sommes, CRC, partitions touchees, contenu des SquashFS.
    python3 tools/verify_custom.py GEMINI_PACK_CUSTOM.BIN [GEMINI_PACK.BIN]"""
import hashlib, json, re, struct, subprocess, sys, tempfile, zlib
from pathlib import Path
ROOT = Path(__file__).resolve().parent.parent
num, md5 = (lambda s: int(s, 0)), (lambda b: hashlib.md5(b).hexdigest())
img = Path(sys.argv[1]).read_bytes(); man = json.loads((ROOT / 'manifest.json').read_text()); o = man['outer']
bad = 0
def check(ok, what):
    global bad
    bad += not ok; print(('ok      ' if ok else 'ERREUR  ') + what)
check(len(img) == man['sourceSize'], 'taille du paquet')
start, size, m = num(o['payloadOffset']), num(o['payloadSize']), num(o['payloadMd5Offset'])
check(img[m:m + 32].decode('latin1') == md5(img[start:start + size]), 'MD5 de la charge utile')
h = img.rfind(b'main update script') - 0x20; n, = struct.unpack_from('>I', img, h + 12)
check(struct.unpack_from('>I', img, h + 24)[0] == zlib.crc32(img[h + 64:h + 64 + n]), 'CRC du script U-Boot')
check(struct.unpack_from('>I', img, h + 4)[0] == zlib.crc32(img[h:h + 4] + bytes(4) + img[h + 8:h + 64]), "CRC de l'en-tete du script")
script = img[h + 64:h + 64 + n]
touched = []
for e in man['entries']:
    off, sz, t = num(e['absOffset']), num(e['size']), num(e['tableEntryOffset'])
    p = img[off:off + sz]; a = script.index(b'echo Updating %s ...' % e['name'].encode()); b = script.find(b'echo Updating ', a + 9)
    pos = 0; blocks = True
    for x in re.finditer(rb'isp_ram_addr (0x[0-9a-fA-F]+) md5sum_value\s+if test "\$md5sum_value" = ([0-9a-f]{32})', script[a:b if b > 0 else None]):
        k = int(x[1], 16); blocks &= md5(p[pos:pos + k]) == x[2].decode(); pos += k
    check(img[t + 32:t + 64].decode('latin1') == md5(p) and blocks and pos == sz, f"partition {Path(e['file']).stem}")
    if md5(p) != e['md5']:
        touched.append(Path(e['file']).stem)
        with tempfile.TemporaryDirectory() as d:
            (Path(d) / 'p').write_bytes(p); r = subprocess.run(['unsquashfs', '-no-xattrs', '-d', d + '/x', d + '/p'], capture_output=True)
            check(r.returncode == 0, f"  relecture complete du SquashFS {touched[-1]}")
print('partitions modifiees :', ', '.join(touched) or 'aucune')
if len(sys.argv) > 2:
    ref = Path(sys.argv[2]).read_bytes()
    check(img[:m] == ref[:m] and img[m + 32:start] == ref[m + 32:start], "en-tete identique a l'original")
sys.exit(1 if bad else 0)
