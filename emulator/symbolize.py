#!/usr/bin/env python3
"""Turn the [crash] lines hwshim prints into symbol names.  usage: symbolize.py ROOT < log"""
import bisect, functools, os, re, subprocess, sys

@functools.lru_cache(None)
def syms(path):
    out = subprocess.run(["arm-linux-gnueabihf-nm", "-DC", "--defined-only", path],
                         capture_output=True, text=True).stdout
    return sorted((int(l.split()[0], 16) & ~1, l.split(None, 2)[2]) for l in out.splitlines())

import signal
signal.signal(signal.SIGPIPE, signal.SIG_DFL)
root = sys.argv[1]
for line in sys.stdin:
    m = re.match(r"\[crash\] (\S+) \+0x([0-9a-f]+)", line)
    if not m:
        if line.startswith("[crash]"): print(line.rstrip())
        continue
    path, off = m[1], int(m[2], 16)
    p = path if path.startswith(root) and os.path.exists(path) else root + path
    s = syms(p) if os.path.exists(p) else []
    base = 0x41acc000 if "libbinder" in path else 0
    i = bisect.bisect(s, (off + 1, "")) - 1
    print(f"{os.path.basename(path)}+{off:#x}  {s[i][1] if i >= 0 else '?'}")
