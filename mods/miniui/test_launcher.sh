#!/bin/sh
# Verifie le repli de launcher.sh avec un faux Launcher qui note comment il a ete lance.
set -eu
here=$(cd "$(dirname "$0")" && pwd); d=$(mktemp -d); trap 'rm -rf "$d"' EXIT
mkdir "$d/nvm"; : > "$d/lib.so"
printf '#!/bin/sh\nif [ -n "${MODE:-}" ]; then echo "miniui" >> %s/log; exit ${RC:-0}; fi\necho stock >> %s/log\n' "$d" "$d" > "$d/stock"; chmod +x "$d/stock"
# LD_PRELOAD est remplace par MODE : le faux lib.so ne se charge pas
sed "s#^STOCK=.*#STOCK=$d/stock#; s#^LIB=.*#LIB=$d/lib.so#; s#LD_PRELOAD=#MODE=#" "$here/launcher.sh" > "$d/run"
boot() { : > "$d/log"; MINIUI_NVM="$d/nvm" sh "$d/run" >/dev/null; tr '\n' ' ' < "$d/log"; }
want() { [ "$2" = "$3" ] && echo "ok  $1" || { echo "ECHEC $1 : '$2' au lieu de '$3'"; exit 1; }; }
want "plantage puis origine"        "$(boot)" "miniui stock "
want "2e demarrage inacheve"        "$(boot)" "miniui stock "
want "3e demarrage inacheve"        "$(boot)" "miniui stock "
want "4e : origine directement"     "$(boot)" "stock "
want "5e : nouvel essai"            "$(boot)" "miniui stock "
want "6e : encore rate, origine"    "$(boot)" "stock "
rm "$d/nvm/miniui.fail"; want "apres un demarrage reussi" "$(boot)" "miniui stock "
echo abc > "$d/nvm/miniui.fail"; want "compteur illisible"  "$(boot)" "miniui stock "
: > "$d/nvm/miniui.off"; want "miniui.off"                  "$(boot)" "stock "
rm "$d/nvm/miniui.off"; rm -r "$d/nvm"; want "memoire absente : origine" "$(boot)" "stock "
