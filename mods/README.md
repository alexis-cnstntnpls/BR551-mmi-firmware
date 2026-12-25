# Firmware modifié

Le dump (`parts/`, `*_fs/`) reste intact. Les modifications s'ajoutent au moment de la construction.
Rien n'a encore tourné sur une vraie box : tout a été vérifié dans l'émulateur.

| ![Accueil](miniui/captures/accueil.png) | ![Véhicule](miniui/captures/vehicule.png) |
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

```bash
sudo emulator/run.sh GEMINI_PACK_CUSTOM.BIN
```

Puis ouvrir <http://localhost:8368>. Flèches = molette, Entrée = appui, Échap = retour, clic = tactile.
Sans argument, le script lance le firmware d'origine. Ni CarPlay, ni Bluetooth, ni vidéo, ni son : il n'y a pas le matériel.

## Ce qui change

- **miniui** : accueil, page véhicule, réglages (accent, fond, horloge, tuiles affichées et leur ordre), scrap de tout
  l'écran, fonctions cachées, guides et radars de recul. Les applications restent celles d'origine.
- **carplay-audio** : l'iPhone demande jusqu'à 2 s de tampon et la box obéit; le correctif plafonne cette demande.
- Les annonces vocales chinoises sont remplacées par les anglaises, ce qui libère 2 Mo.

Autorisation et anti-copie (`test_pub.key`, `mtd26/28`) ne sont pas touchées.

## Si ça se passe mal

`launcher.sh` remplace `bin/Launcher` et lance l'original, conservé dans `bin/stock/`, avec miniui par-dessus.

- Plantage : l'interface d'origine prend le relais aussitôt.
- Écran figé : après trois démarrages interrompus avant 20 s, le suivant se fait avec l'interface d'origine.
- Retour volontaire : Réglages > À propos, appuyer, redémarrer (vaut pour un démarrage).
- Retour complet : reflasher le `GEMINI_PACK.BIN` d'origine.

Ce filet couvre l'interface, pas une coupure de courant pendant le flash.

## À vérifier sur la voiture

- **CAN** : on ignore quelles trames le boîtier relaie. Page Véhicule, tourner la molette pour les voir. Avec une clé USB
  branchée, elles sont enregistrées dans `can.log`. Les conversions viennent des BMW série E et ne sont pas confirmées sur R56.
- **Scrap** : passe par `MID_DISP_Set_OSD_Window_Scaling`. Si la puce refuse, seules les pages de miniui sont réduites.
  Sans confirmation, les marges reviennent seules au bout de 15 s.
- **Recul** : angle et capteurs viennent du même appel que l'original. Le tracé des guides est à ajuster à l'œil (hauteur réglable);
  ne pas s'y fier avant.
- **Tactile** : l'interface le gère, mais l'écran d'origine n'a pas de dalle. Pilote présent : Goodix GT9xx sur I²C
  (`touch-driver.ko`).
- **Fonctions cachées** : ce sont des interrupteurs du firmware; certains services ne feront rien sur cette box.

## Recompiler miniui

`mods/miniui/build.sh`, avec les en-têtes Qt 5.3.2 et le `qconfig.h` fourni. La Qt de la box utilise `qreal = float`
et plusieurs `QT_NO_*` : une autre configuration compile mais plante.
