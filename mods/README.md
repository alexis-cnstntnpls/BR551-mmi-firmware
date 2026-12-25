# Firmware modifié

Le dump (`parts/`, `*_fs/`) reste intact. Les modifications s'ajoutent au moment de la construction.
Rien n'a encore tourné sur une vraie box : tout a été vérifié dans l'émulateur.

| ![Accueil](miniui/captures/accueil.png) | ![Menus d'origine](miniui/captures/origine.png) |
|---|---|
| ![Réglages](miniui/captures/reglages.png) | ![Recul](miniui/captures/recul.png) |

## Construire

Il faut ton `GEMINI_PACK.BIN` d'origine (son en-tête n'est pas dans le dépôt), Linux ou WSL2.

```bash
sudo apt install python3 squashfs-tools qemu-user-static git-lfs
```
```bash
git lfs pull
```
```bash
python3 tools/build_custom.py GEMINI_PACK.BIN GEMINI_PACK_CUSTOM.BIN
```
```bash
python3 tools/verify_custom.py GEMINI_PACK_CUSTOM.BIN GEMINI_PACK.BIN
```

Options : `--no-ui`, `--no-audio`, `--media-ms 400` (tampon de la musique CarPlay, 300 par défaut).

## Essayer sur le PC

Pas besoin du fichier d'origine :

```bash
sudo emulator/run.sh
```

Puis ouvrir <http://localhost:8368>. Flèches haut/bas = molette, Entrée = appui, Échap = retour, gauche = barre latérale, clic = tactile.
`--origine` lance l'interface d'origine, `GEMINI_PACK_CUSTOM.BIN` un firmware construit. Au démarrage, valider le message CarPlay avec Entrée.
Ni CarPlay, ni Bluetooth, ni vidéo, ni son : il n'y a pas le matériel. Quitter les pages Bluetooth ou WebLink d'origine y provoque un plantage,
avec ou sans nos modifications; l'interface d'origine prend alors le relais, relancer le script.

## Ce qui change

- **miniui** : accueil à la manière de l'iDrive 6 des MINI, réglages, scrap de tout l'écran, caméra de recul. Les menus d'origine gardent leurs
  fonctions, seules leur apparence (`skin.h`) et leur traduction française changent.
- **Cadran rond** : tous les écrans tiennent dans la partie visible sous le compteur, avec une marge de sécurité. À ajuster dans Réglages > Forme du cadran.
- **Recul** : grande image à gauche sur fond bleu, radars à droite. Radars, radars avant, trajectoire et plein écran se désactivent séparément.
- **Données de la voiture** : page Ma MINI, demandées au microcontrôleur (`canpoll.h`, détails dans [docs/MATERIEL.md](../docs/MATERIEL.md)).
- **Langues** : nos textes suivent la langue de la box, dans les 13 qu'elle propose (`i18n.h`). Le français d'origine est corrigé et complété
  (`francais.h`). Les autres langues n'ont pas été relues par des natifs.
- **Ta photo** : la MINI verte est intégrée. Pour en changer, `voiture.png` (détourée) ou `voiture.jpg` sur une clé USB, puis Réglages > Photo de la voiture. Ou `--photo` à la construction.
- **CarPlay** : l'icône de retour au menu s'appelle MINI et porte le logo (`carplay/`). L'iPhone n'accepte qu'une image : elle est faite pour le clair et le sombre.
- **Options cachées** : réglages présents dans le firmware mais absents de ses menus.
  - *Adaptation à l'écran MINI* : raccourci d'origine, met 40 de marge à gauche et à droite de CarPlay.
  - *Touches de volume : son de la box* : les touches de volume reçues par la box règlent son propre volume.
  - *Rétroéclairage automatique* : suit la luminosité envoyée par la voiture, seulement sur un type de matériel (0x11).
  - *Alerte d'erreur CAN* : message quand le bus CAN ne répond pas. Active d'origine.
- **carplay-audio** : l'iPhone demande jusqu'à 2 s de tampon et la box obéit; le correctif plafonne cette demande.
- Les annonces vocales chinoises sont remplacées par les anglaises, ce qui libère 2 Mo.

Police : Mukta (SIL OFL), renommée. Autorisation et anti-copie (`test_pub.key`, `mtd26/28`) ne sont pas touchées.

## Si ça se passe mal

`launcher.sh` remplace `bin/Launcher` et lance l'original, conservé dans `bin/stock/`, avec miniui par-dessus.

- Plantage : l'interface d'origine prend le relais aussitôt.
- Écran figé : après trois démarrages interrompus avant 20 s, le suivant se fait avec l'interface d'origine.
- Retour volontaire : Réglages > À propos, appuyer, redémarrer (vaut pour un démarrage).
- Box qui ne démarre plus : `ISPBOOOT.BIN` et touche BACK, voir [docs/MATERIEL.md](../docs/MATERIEL.md). **À avoir sous la main avant de flasher.**

Ce filet couvre l'interface, pas une coupure de courant pendant le flash.

## À vérifier sur la voiture

- **Données** : avec une clé USB branchée, les trames reçues sont notées dans `can.log`. Une valeur jamais reçue n'est pas affichée.
- **Scrap** : passe par `MID_DISP_Set_OSD_Window_Scaling`. Si la puce refuse, seules les pages de miniui sont réduites. Sans confirmation, les
  marges reviennent seules au bout de 15 s.
- **Recul** : l'image est redimensionnée par la fonction du firmware (`CameraWindowMng`), invisible dans l'émulateur. Si elle est décalée du cadre,
  passer sur « Image en plein écran ». Angle et capteurs viennent du même appel que l'original, le tracé est à ajuster à l'œil. Ne pas s'y fier avant.

Voir aussi [docs/MATERIEL.md](../docs/MATERIEL.md) : secours, tactile, DIP, CAN.

## Recompiler miniui

`mods/miniui/build.sh`, avec les en-têtes Qt 5.3.2 et le `qconfig.h` fourni. La Qt de la box utilise `qreal = float`
et plusieurs `QT_NO_*` : une autre configuration compile mais plante.
