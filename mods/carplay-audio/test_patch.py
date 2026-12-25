#!/usr/bin/env python3
"""Execute les deux blocs patches dans Unicorn (pip install unicorn) et verifie le resultat."""
import struct, sys
from pathlib import Path
from unicorn import *
from unicorn.arm_const import *
from patch_carplay_audio import patch

SRC = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parents[2] / "spsdk_fs/lib/libcarplay_plugin.so"
orig = SRC.read_bytes(); new = patch(orig, 300, 200)
S, T = 0x400000, 0x500000   # session, flux

def run(img, start, end, regs, rate=44100):
    u = Uc(UC_ARCH_ARM, UC_MODE_THUMB); u.mem_map(0, 0x100000); u.mem_write(0, img[:0xb0000])
    u.mem_map(S, 0x2000); u.mem_map(T, 0x2000); u.mem_map(0x600000, 0x1000)
    u.reg_write(UC_ARM_REG_SP, 0x600800); u.reg_write(UC_ARM_REG_R4, S); u.reg_write(UC_ARM_REG_R5, T)
    u.mem_write(T + 72, struct.pack("<I", rate))
    for r, v in regs.items(): u.reg_write(r, v)
    u.emu_start(start | 1, end, count=200)
    assert u.reg_read(UC_ARM_REG_PC) == end, hex(u.reg_read(UC_ARM_REG_PC))
    return u

def media(img, end, ms, rate):
    u = run(img, 0x47880, end, {UC_ARM_REG_R0: ms}, rate)
    return struct.unpack("<II", u.mem_read(S + 2124, 8))

for rate in (44100, 48000):
    # l'original, jusqu'a la fin du calcul : aucune limite
    assert media(orig, 0x4789C, 2000, rate) == (rate * 2,) * 2
    for ms, want in ((0, 300), (100, 100), (299, 299), (300, 300), (1000, 300), (2000, 300)):
        assert media(new, 0x478D0, ms, rate) == (rate * want // 1000,) * 2, (ms, rate)
for ms, want in ((32, 32), (80, 80), (200, 200), (201, 200), (1500, 200), (1 << 33, 200)):
    u = run(new, 0x4C696, 0x4C6E8, {UC_ARM_REG_R6: ms & 0xFFFFFFFF, UC_ARM_REG_R7: ms >> 32})
    assert (u.reg_read(UC_ARM_REG_R6), u.reg_read(UC_ARM_REG_R7)) == (want, 0), ms
diff = [i for i in range(len(orig)) if orig[i] != new[i]]
assert all(0x47880 <= i < 0x478D0 or 0x4C696 <= i < 0x4C6E8 for i in diff)
print("OK : plafonds respectes, valeurs basses conservees, rien d'autre modifie")
