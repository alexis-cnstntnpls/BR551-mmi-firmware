#!/bin/sh
# Diagnostic, lance par la box elle-meme quand on branche une cle USB (/etc/usb_action_8368-U).
# Rien n'est modifie dans la box : le resultat va dans diag-*.txt, sur la cle.
# 1. releve d'informations (une minute environ); 2. boutons de la facade de l'autoradio (deux minutes).
export PATH=/bin:/sbin:/usr/bin:/usr/sbin:/usr/local/bin
dir=$(dirname "$0")
n=1; while [ -e "$dir/diag-$n.txt" ]; do n=$((n + 1)); done
out="$dir/diag-$n.txt"

# Acces a distance, SEULEMENT si la cle contient code.txt (8 caracteres au moins). Console root par telnet, port 2323, sur le Wi-Fi de la
# box uniquement. Le mot de passe de ce Wi-Fi est le meme sur toutes ces box : le code est la vraie protection. Fermeture au bout de
# deux heures ou a l'extinction, rien n'est installe.
acces() {
    code=$(head -n 1 "$dir/code.txt" | tr -d '\r\n')
    [ ${#code} -ge 8 ] || { echo "code.txt : 8 caracteres au moins, acces ferme"; return; }
    t=0; while :; do
        ip=$(ifconfig "$reseau" 2>/dev/null | sed -n 's/.*inet addr:\([0-9.]*\).*/\1/p'); [ -n "$ip" ] && break
        [ $t -ge 60 ] && { echo "pas de Wi-Fi, acces ferme"; return; }
        sleep 1; t=$((t + 1))
    done
    (umask 077; echo "$code" > /tmp/acces.code; cat > /tmp/acces.sh <<'PORTE'
#!/bin/sh
export PATH=/bin:/sbin:/usr/bin:/usr/sbin:/usr/local/bin
trap '' INT QUIT TSTP
for n in 1 2 3; do
    printf 'code : '; read -r -s x || exit 1; echo
    [ "$x" = "$(cat /tmp/acces.code)" ] && { trap - INT QUIT TSTP; cd /; exec /bin/sh -i; }
    sleep 3
done
PORTE
    chmod 700 /tmp/acces.sh)
    [ -e /dev/pts/ptmx ] || { mkdir -p /dev/pts; mount -t devpts devpts /dev/pts; }
    telnetd -F -b "$ip:2323" -l /tmp/acces.sh > /dev/null 2>&1 & pid=$!
    (sleep "$duree"; kill $pid; rm -f /tmp/acces.code) > /dev/null 2>&1 &
    sleep 1; kill -0 $pid && echo "ouvert : telnet $ip 2323"
}
reseau=wlan0; duree=7200
[ -f "$dir/code.txt" ] && { acces > "$dir/acces.txt" 2>&1; sync; }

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

# Boutons < > de la facade : une fois par seconde, on demande a l'autoradio (CHAMP2, adresse 0x63) quelle touche est enfoncee.
# Trame 0x6F4 "63 03 22 D0 13", lecture seule. C'est le firmware d'origine qui note les reponses (0x663) dans mcu.log, sur cette cle :
# "F4 04 62 D0 13 xx", xx = 04 pour <, 05 pour >, 00 sans appui. La trame passe par le microcontroleur, comme celles du firmware.
port=$(grep -h "bin/mcusrv" /tmp/sp/application/appinfo.rc /application/appinfo.rc 2>/dev/null | sed -n '1s/.*mcusrv \([0-9]\) .*/\1/p')
tty=/dev/ttyS$port
{
    echo; echo "===== boutons de la facade, port $tty"
    if [ -n "$port" ] && [ -e "$tty" ]; then
        printf '\377\125\012\373\000\000\006\143\000\000\000\000\156' > "$tty"; sleep 1                       # abonnement aux reponses
        printf '\377\125\014\374\000\000\006\364\005\143\003\042\320\136\275' > "$tty"; sleep 2                       # temoin : question deja posee par le firmware
        echo "debut $(cat /proc/uptime)"; i=0
        while [ $i -lt 120 ]; do printf '\377\125\014\374\000\000\006\364\005\143\003\042\320\023\162' > "$tty"; sleep 1; i=$((i + 1)); done
        echo "fin $(cat /proc/uptime)"
    else echo "port introuvable"; fi
    echo "===== FIN DES BOUTONS"
} >> "$out" 2>&1
sync
