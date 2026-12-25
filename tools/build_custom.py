#!/usr/bin/env python3
"""Construit un GEMINI_PACK modifie a partir du GEMINI_PACK.BIN d'origine.

    python3 tools/build_custom.py GEMINI_PACK.BIN GEMINI_PACK_CUSTOM.BIN
    python3 tools/build_custom.py ... --media-ms 400      # tampon CarPlay plus grand si le son coupe
    python3 tools/build_custom.py ... --no-ui | --no-audio

Il faut : python3 et squashfs-tools (>= 4.4, avec LZO). Le dump du depot n'est jamais modifie.
Seuls spapp (interface) et spsdk (audio CarPlay) sont reconstruits; tout autre octet reste celui d'origine,
hors sommes de controle.
"""
import argparse, hashlib, json, re, shutil, struct, subprocess, sys, tempfile, zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
STOCK_SHA = '026caf0e292b74d48ce274211295abd3028b4ef1fd58027e03fc6effe3bda4e6'
md5 = lambda b: hashlib.md5(b).hexdigest().encode()
num = lambda s: int(s, 0)


def run(*a):
    r = subprocess.run([str(x) for x in a], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if r.returncode:
        sys.exit(f'echec : {a[0]}\n{r.stdout[-2000:]}')
    return r.stdout


def rebuild(blob, slot, work, name, edit):
    """Extrait un SquashFS, applique edit(dossier), le reconstruit au format d'origine."""
    src, tree, out = work / f'{name}.bin', work / name, work / f'{name}.new'
    src.write_bytes(blob)
    run('unsquashfs', '-no-xattrs', '-d', tree, src)
    edit(tree)
    run('mksquashfs', tree, out, '-comp', 'lzo', '-Xalgorithm', 'lzo1x_999', '-Xcompression-level', '9', '-b', '32768',
        '-noappend', '-no-exports', '-no-xattrs', '-all-root', '-no-progress', '-mkfs-time', struct.unpack_from('<I', blob, 8)[0])
    new = out.read_bytes()
    if len(new) > slot:                                     # seul le remplissage final est retirable
        used = struct.unpack_from('<Q', new, 40)[0]
        if used > slot:
            sys.exit(f'{name} : {used} octets, pour un emplacement de {slot}. Rien n\'a ete ecrit.')
        new = new[:slot]
    print(f'{name} : {len(new)} / {slot} octets')
    return new.ljust(slot, b'\0')


def add_ui(tree, photo=None):
    ui = ROOT / 'mods/miniui'
    (tree / 'etc/miniui').mkdir()
    shutil.copyfile(photo or ui / 'voiture.png', tree / 'etc/miniui/voiture.png')
    for f in ('Mukta-500.ttf', 'Mukta-600.ttf'):                    # police libre (SIL OFL)
        shutil.copyfile(ui / f, tree / 'etc/miniui' / f)
    # Icone de retour dans CarPlay. Le nom est fixe par libapis, donc remplace dans miniui.
    cfg = tree / 'etc/carplay/carplay_config.xml'
    xml = cfg.read_text(encoding='utf-8')
    for tag, size in (('oemIconDefault', 256), ('oemIcon120', 120), ('oemIcon180', 180), ('oemIcon256', 256)):
        xml, n = re.subn(rf'(<{tag} value=")\w+("[\s\S]*?<path value=")[^"]*', rf'\g<1>true\g<2>/application/etc/miniui/icone{size}.png', xml, count=1)
        if n != 1:
            sys.exit(f'carplay_config.xml : {tag} introuvable')
    cfg.write_text(xml, encoding='utf-8')
    for size in (120, 180, 256):
        shutil.copyfile(ui / f'carplay/icone{size}.png', tree / f'etc/miniui/icone{size}.png')
    (tree / 'bin/stock').mkdir()
    (tree / 'bin/Launcher').rename(tree / 'bin/stock/Launcher')
    for src, dst, mode in (('launcher.sh', 'bin/Launcher', 0o755), ('libminiui.so', 'lib/libminiui.so', 0o755)):
        shutil.copyfile(ui / src, tree / dst)
        (tree / dst).chmod(mode)
    # Place : les annonces chinoises deviennent les anglaises (memes noms, dedupliquees par SquashFS).
    for f in (tree / 'etc/speech_voice').iterdir():
        shutil.copyfile(tree / 'etc/speech_voice_en' / f.name, f)


def fix_script(img, start, size, entries):
    """Met a jour les MD5 par bloc du script U-Boot, puis les CRC de son en-tete uImage."""
    name = img.rfind(b'main update script', start + size - min(size, 0x40000), start + size)
    head = name - 0x20
    if name < 0 or img[head:head + 4] != b'\x27\x05\x19\x56':
        sys.exit('script de mise a jour introuvable')
    dsize, = struct.unpack_from('>I', img, head + 12)
    length, = struct.unpack_from('>I', img, head + 64)
    base = head + 72
    text = bytes(img[base:base + length])
    pat = re.compile(rb'md5sum \$isp_ram_addr (0x[0-9a-fA-F]+) md5sum_value\s+if test "\$md5sum_value" = ([0-9a-fA-F]{32}) ; then')
    for e in entries:
        mark = b'echo Updating %s ...' % e['name'].encode()
        a = text.index(mark)
        b = text.find(b'echo Updating ', a + len(mark))
        done, off = 0, num(e['absOffset'])
        for m in pat.finditer(text, a, b if b > 0 else len(text)):
            n = int(m[1], 16)
            img[base + m.start(2):base + m.end(2)] = md5(img[off + done:off + done + n])
            done += n
        if done != num(e['size']):
            sys.exit(f"{e['name']} : {done} octets verifies par le script, {num(e['size'])} attendus")
    struct.pack_into('>I', img, head + 24, zlib.crc32(img[head + 64:head + 64 + dsize]))
    struct.pack_into('>I', img, head + 4, 0)
    struct.pack_into('>I', img, head + 4, zlib.crc32(img[head:head + 64]))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('original'); p.add_argument('sortie')
    p.add_argument('--no-ui', action='store_true'); p.add_argument('--no-audio', action='store_true')
    p.add_argument('--photo', help="photo de l'accueil (PNG detoure de preference, sinon JPEG)")
    p.add_argument('--media-ms', default='300'); p.add_argument('--main-ms', default='200')
    p.add_argument('--sans-verif-origine', action='store_true', help=argparse.SUPPRESS)
    if len(sys.argv) == 3 and sys.argv[1] == '--arbre':        # pour l'emulateur : pose l'interface sur un spapp deja extrait
        return add_ui(Path(sys.argv[2]))
    a = p.parse_args()
    if Path(a.sortie).resolve() == Path(a.original).resolve():
        sys.exit("la sortie ecraserait l'original")
    img = bytearray(Path(a.original).read_bytes())
    if hashlib.sha256(img).hexdigest() != STOCK_SHA and not a.sans_verif_origine:
        sys.exit("Ce n'est pas le GEMINI_PACK.BIN d'origine attendu (SHA-256 different). Arret.")
    man = json.loads((ROOT / 'manifest.json').read_text())
    parts = {Path(e['file']).stem: e for e in man['entries']}

    def audio(tree):
        lib = tree / 'lib/libcarplay_plugin.so'
        run(sys.executable, ROOT / 'mods/carplay-audio/patch_carplay_audio.py', lib, tree.parent / 'cp.so', '--media-ms', a.media_ms, '--main-ms', a.main_ms)
        shutil.copyfile(tree.parent / 'cp.so', lib)

    jobs = ([] if a.no_ui else [('spapp', lambda t: add_ui(t, a.photo))]) + ([] if a.no_audio else [('spsdk', audio)])
    with tempfile.TemporaryDirectory() as tmp:
        for name, edit in jobs:
            off, size = num(parts[name]['absOffset']), num(parts[name]['size'])
            blob = bytes(img[off:off + size])
            if md5(blob).decode() != parts[name]['md5']:
                sys.exit(f"{name} : contenu different du dump")
            img[off:off + size] = rebuild(blob, size, Path(tmp), name, edit)
    for e in man['entries']:
        off, t = num(e['absOffset']), num(e['tableEntryOffset'])
        img[t + 0x20:t + 0x40] = md5(img[off:off + num(e['size'])])
    o = man['outer']
    start, size = num(o['payloadOffset']), num(o['payloadSize'])
    fix_script(img, start, size, man['entries'])
    m = num(o['payloadMd5Offset'])
    img[m:m + 32] = md5(img[start:start + size])
    Path(a.sortie).write_bytes(img)
    print(f'{a.sortie} ecrit, SHA-256 {hashlib.sha256(img).hexdigest()}')


if __name__ == '__main__':
    main()
