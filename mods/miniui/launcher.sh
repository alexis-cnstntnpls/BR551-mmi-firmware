#!/bin/sh
# Remplace /application/bin/Launcher. L'original, intact, est dans bin/stock/.
# Plantage de miniui : l'interface d'origine prend le relais aussitot.
# Trois demarrages de suite jamais arrives a terme (ecran fige) : le suivant se fait avec l'origine, puis nouvel essai.
STOCK=/application/bin/stock/Launcher
LIB=/application/lib/libminiui.so
NVM=${MINIUI_NVM:-/media/flash/nvm}

n=0
[ -r $NVM/miniui.fail ] && read n < $NVM/miniui.fail
case "$n" in ''|*[!0-9]*) n=0 ;; esac

if [ -r $LIB ] && [ ! -e $NVM/miniui.off ]; then
    if [ "$n" -ge 3 ]; then
        echo 2 > $NVM/miniui.fail
    elif echo $((n + 1)) 2>/dev/null > $NVM/miniui.fail; then
        LD_PRELOAD=$LIB $STOCK "$@"
        echo "miniui: arret ($?), interface d'origine"
    fi
fi
exec $STOCK "$@"
