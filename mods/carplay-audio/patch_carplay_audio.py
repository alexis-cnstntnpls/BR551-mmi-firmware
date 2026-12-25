#!/usr/bin/env python3
"""Plafonne le tampon audio CarPlay de libcarplay_plugin.so.

    python3 patch_carplay_audio.py spsdk_fs/lib/libcarplay_plugin.so sortie.so --media-ms 300

La box attend d'avoir recu `latencyMs` (flux media, type 102) ou `bufferMs` (types 100/101/106)
millisecondes d'audio avant de jouer. Ces valeurs viennent de l'iPhone et ne sont pas plafonnees.
Le patch les limite; une valeur deja plus basse est conservee. Il ne fait que remplacer deux blocs
qui servaient a ecrire des logs et la surcharge interne inutilisee : taille du fichier inchangee.
"""
import argparse, hashlib, struct, sys
from pathlib import Path

ORIG_SHA256 = "7d1d15e15f3be805e0b704220a46cd52b28f745fb15fd409a816a8dad40d22e2"
NOP = bytes.fromhex("00bf")

def movw(rd, imm):
    """MOVW Rd,#imm16 (Thumb-2, T3)."""
    return struct.pack("<HH", 0xF240 | (imm >> 11 & 1) << 10 | imm >> 12,
                       (imm >> 8 & 7) << 12 | rd << 8 | imm & 0xFF)

# (adresse, fin, registre de la limite, code apres le movw)
MEDIA = (0x47880, 0x478D0, 3, bytes.fromhex("421e9a4228bf18468246aa6cd64b4243a2fb03239b09c4f84c38c4f8503800f015b8"))
MAIN = (0x4C696, 0x4C6E8, 2, bytes.fromhex("964277f1000301db1646002700f01fb8"))

def patch(data, media_ms, main_ms):
    out = bytearray(data)
    for (start, end, reg, code), ms in ((MEDIA, media_ms), (MAIN, main_ms)):
        new = movw(reg, ms) + code
        out[start:end] = new + NOP * ((end - start - len(new)) // 2)
    assert len(out) == len(data)
    return bytes(out)

def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("source", type=Path)
    p.add_argument("output", type=Path)
    p.add_argument("--media-ms", type=int, default=300, help="plafond musique (defaut 300)")
    p.add_argument("--main-ms", type=int, default=200, help="plafond appels/Siri/navigation (defaut 200)")
    a = p.parse_args()
    for ms in (a.media_ms, a.main_ms):
        if not 32 <= ms <= 5000:
            p.error("valeur attendue entre 32 et 5000 ms")
    data = a.source.read_bytes()
    if hashlib.sha256(data).hexdigest() != ORIG_SHA256:
        sys.exit("Refus : ce n'est pas la version attendue de libcarplay_plugin.so.")
    if a.output.resolve() == a.source.resolve():
        sys.exit("Refus : la sortie ecraserait l'original.")
    a.output.write_bytes(patch(data, a.media_ms, a.main_ms))
    print(f"{a.output} : media <= {a.media_ms} ms, main <= {a.main_ms} ms")

if __name__ == "__main__":
    main()
