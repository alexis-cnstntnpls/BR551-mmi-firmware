#!/bin/sh
# Diagnostic en LECTURE SEULE, lance par la box elle-meme quand on branche une cle USB (/etc/usb_action_8368-U).
# Rien n'est ecrit dans la box : le resultat va dans diag-*.txt, sur la cle.
export PATH=/bin:/sbin:/usr/bin:/usr/sbin:/usr/local/bin
dir=$(dirname "$0")
n=1; while [ -e "$dir/diag-$n.txt" ]; do n=$((n + 1)); done
out="$dir/diag-$n.txt"

# Volontairement absents, car des lectures de ce genre ont redemarre un appareil voisin (projet eannon-x3-fw-reverse) :
# flash brute (nanddump, fw_printenv), /proc/tty/driver et /proc/<mcusrv>/{fd,status,maps}. Registres non lus non plus.
part() { sync; echo; echo "===== $1"; shift; "$@" 2>&1; }
# Un bus I2C bloque ne doit pas bloquer la suite : arret au bout de 40 s.
scan() {
    i2cdetect -y -r "$1" 2>&1 & pid=$!; t=0
    while kill -0 $pid 2>/dev/null; do
        [ $t -ge 40 ] && { kill $pid; echo "arret : bus trop lent ou bloque"; break; }
        sleep 1; t=$((t + 1))
    done
}
kernel() { dmesg | grep -iE "i2c|gtp|goodix|iacp|gpio|memory:|machine|cpu:|usb [0-9]|new .*speed"; }

{
    echo "miniui diag 1"; uptime
    part "memoire (128 Mo = 8368-U, 256 ou 512 Mo = 8368-XU)" grep -E "MemTotal|MemFree" /proc/meminfo
    part "noyau" cat /proc/version /proc/cmdline
    part "pilote tactile" cat /proc/sp_touch
    part "configuration Goodix" cat /proc/gt9xx_config
    part "modules" lsmod
    part "messages du noyau" kernel
    part "bus I2C" i2cdetect -l
    part "peripheriques d'entree" cat /proc/bus/input/devices
    part "interruptions" cat /proc/interrupts
    part "peripheriques USB" lsusb
    part "bus 0 (puce Apple attendue en 11)" scan 0
    part "bus 1 (dalle attendue en 5d ou 14)" scan 1
    echo; echo "===== FIN"
} > "$out" 2>&1
sync
