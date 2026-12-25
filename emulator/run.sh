#!/bin/sh
# Lance l'interface du firmware sur un PC (Linux ou WSL2), ecran dans le navigateur.
#
#   sudo emulator/run.sh                          nouvelle interface, a partir de parts/ du depot
#   sudo emulator/run.sh --origine                interface d'origine
#   sudo emulator/run.sh GEMINI_PACK_CUSTOM.BIN   firmware construit par tools/build_custom.py
#   sudo emulator/run.sh --reset ...              repart sans les reglages enregistres
#
# Ecran 800x480 comme la box sur un ecran 6,5 pouces. EMU_W=1280 EMU_H=480 changent le format d'ecran, EMU_PORT le port, EMU_DIR le dossier de travail.
# Il faut : python3 squashfs-tools qemu-user-static. Puis ouvrir http://localhost:8368
set -eu
here=$(cd "$(dirname "$0")" && pwd)
[ "$(id -u)" = 0 ] || { echo "A lancer avec sudo (chroot et montages)."; exit 1; }
reset=0; ui=1
while :; do case "${1:-}" in --reset) reset=1 ;; --origine) ui=0 ;; *) break ;; esac; shift; done
pack=${1:-}; [ -z "$pack" ] || pack=$(readlink -f "$pack")
if [ -z "${EMU_NS:-}" ]; then          # montages et processus prives : tout disparait a la sortie
    [ $ui = 1 ] || set -- --origine "$@"
    [ $reset = 0 ] || set -- --reset "$@"
    EMU_NS=1 exec unshare -m -p -f --kill-child --propagation private "$0" "$@"
fi
for c in unsquashfs python3 qemu-arm-static; do command -v $c >/dev/null || { echo "Il manque $c : apt install squashfs-tools python3 qemu-user-static"; exit 1; }; done
work=${EMU_DIR:-/var/tmp/br551-emu}; R=$work/root
mkdir -p "$work"; [ $reset = 0 ] || rm -rf "$work/nvm"; mkdir -p "$work/nvm/Sunplus"

# Partitions, extraites a nouveau seulement si la source a change
[ -z "$pack" ] || ui=0
tag="$ui $(stat -c '%n %s %Y' "${pack:-$here/../parts/spapp.bin}" "$here/../mods/miniui/libminiui.so")"
if [ "$(cat "$work/tag" 2>/dev/null)" != "$tag" ]; then
    rm -rf "$work/tag" "$work/root" "$work/spsdk" "$work/spapp"
    python3 - "$here/.." "$work" "$pack" <<'P'
import json, sys
from pathlib import Path
repo, work, pack = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
for e in json.loads((repo / 'manifest.json').read_text())['entries']:
    n = Path(e['file']).stem
    if n not in ('rootfs', 'spsdk', 'spapp'): continue
    if pack:
        with open(pack, 'rb') as f: f.seek(int(e['absOffset'], 0)); b = f.read(int(e['size'], 0))
    else: b = (repo / e['file']).read_bytes()
    if b[:4] != b'hsqs': sys.exit(f'{n} : pas un SquashFS. Pour parts/, lancer d abord : git lfs pull')
    (work / f'{n}.bin').write_bytes(b)
P
    unsquashfs -no-xattrs -d "$work/root" "$work/rootfs.bin" >/dev/null &
    unsquashfs -no-xattrs -d "$work/spsdk" "$work/spsdk.bin" >/dev/null &
    unsquashfs -no-xattrs -d "$work/spapp" "$work/spapp.bin" >/dev/null &
    wait; rm -f "$work"/rootfs.bin "$work"/spsdk.bin "$work"/spapp.bin
    [ $ui = 0 ] || python3 "$here/../tools/build_custom.py" --arbre "$work/spapp"
    echo "$tag" > "$work/tag"
fi

# Programmes ARM lances par le firmware lui-meme (sh, cat...)
b=/proc/sys/fs/binfmt_misc
[ -e $b/register ] || mount -t binfmt_misc none $b
ls $b | grep -q '^qemu-arm$' || echo ':qemu-arm:M::\x7fELF\x01\x01\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x02\x00\x28\x00:\xff\xff\xff\xff\xff\xff\xff\x00\xff\xff\xff\xff\xff\xff\xff\xff\xfe\xff\xff\xff:'"$(command -v qemu-arm-static)"':F' > $b/register

mount -t tmpfs tmpfs "$R/tmp"; mount -t tmpfs tmpfs "$R/dev"
for d in application home media/flash/nvm media/flash/userdata media/sda1 mnt var/run var/lock system/lib log usr/local; do mkdir -p "$R/tmp/sp/$d"; done
mount --bind "$work/spapp" "$R/tmp/sp/application"; mount --bind "$work/spsdk" "$R/tmp/sp/usr/local"
mount --bind "$work/nvm" "$R/tmp/sp/media/flash/nvm"
mount -t proc proc "$R/proc"; echo 'console=ttyS0 cartype=0' > "$R/tmp/cmdline"; mount --bind "$R/tmp/cmdline" "$R/proc/cmdline"
for n in "null 3" "zero 5" "random 8" "urandom 9"; do set -- $n; mknod -m 666 "$R/dev/$1" c 1 "$2"; done
for n in WBChl btChl dev_gpeq dev_gplt8619c dev_gpver mem mtd14 mtd26 mtd28 touch_conf tty0 ttyS1 ttyS3 ttyS4 ttyUSB0; do mknod -m 666 "$R/dev/$n" c 1 3; done
mkdir "$R/dev/input" "$R/dev/shm"; touch "$R/dev/fb0" "$R/dev/binder"
echo 0123456789abcdef0123456789abcdef > "$R/etc/machine-id"
mkfifo "$R/tmp/ctl"
cp "$here/hwshim.so" "$here/qtinput.so" "$R/tmp/"; echo /tmp/hwshim.so > "$R/etc/ld.so.preload"

chroot "$R" /usr/bin/env -i HOME=/root PATH=/sbin:/usr/sbin:/bin:/usr/bin:/usr/local/bin:/application/bin \
  LD_LIBRARY_PATH=/media/flash/nvm/lib:/lib:/usr/lib:/usr/local/lib:/usr/local/qt/lib:/application/lib:/application/lib/module/default:/application/lib/module \
  LD_HWCAP_MASK=0 QT_QPA_FONTDIR=/application/fonts QT_QPA_PLATFORM_PLUGIN_PATH=/usr/local/qt/plugins QT_IMG_MALLOC_KSIZEMAX=20480 \
  SP_CONFIG_GLB_GMNCFG_MODEL_APP_CFG=sunplus/sunplus_XU_demo_openallfunc HWSHIM_CTL=/tmp/ctl HWSHIM_W=${EMU_W:-800} HWSHIM_H=${EMU_H:-480} TZ="${TZ:-CET-1CEST,M3.5.0,M10.5.0/3}" \
  /application/bin/Launcher -platform linuxfb > "$work/launcher.log" 2>&1 &
trap 'exit 0' INT TERM
echo "Journal : $work/launcher.log"
python3 "$here/viewer.py" "$R/tmp" "${EMU_PORT:-8368}"
