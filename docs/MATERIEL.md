# Matériel : ce qu'on sait, et d'où ça vient

**Lu** = trouvé dans ton firmware. **Web** = trouvé en ligne. **À vérifier** = personne ne l'a confirmé sur ta box.

## La box

| | | Source |
|---|---|---|
| Concepteur | « GPlink » (Lu : `CPIcon_gplink.png`, `#gplink added`). Il fait aussi les box Andream, Carlinkit, IndiWork et BimmerTech Prime | Lu / [forum](https://f30.bimmerpost.com/forums/showthread.php?t=1675929) |
| Puce principale | Très probablement Sunplus **SPHE8368-XU** : Cortex-A7, eLQFP-128, 256 ou 512 Mo de DDR3 intégrée, LVDS double. Chargeur, noyau et SDK sont compilés pour `gemini_8368_XU`. La 8368-U (128 Mo) n'est pas exclue : le marquage ou la mémoire vue par Linux trancheront | Lu / [Sunplus](https://w3.sunplus.com/products/sphe8368-XU.asp) |
| Ports USB | Deux déclarés : alimentation commandée par les GPIO 7 et 87. L'un sort par le faisceau, l'autre sert sans doute au Wi-Fi (puce 8811CU, USB) | Lu |
| Micrologiciel | client `BR551`, produit `X_0004_000b_`, SDK 13.0.1 | Lu |
| Microcontrôleur | Séparé : il lit le CAN et les DIP, et parle à Linux en série à 115200 bauds. Un STM32F105 a été vu sur une box cousine | Lu / [forum](https://f30.bimmerpost.com/forums/showthread.php?t=1675929&page=23) |
| Programme du microcontrôleur | `CMCU_G.bin` : 70 868 octets, non chiffré, code ARM chargé en 0x08007000, deux bus CAN. Le firmware connaît une vingtaine de variantes (`BMCU`, `CMCU`, `NMCU`…) selon le véhicule | Lu |
| Définition de l'écran | Le chargeur la choisit au démarrage : 800 × 480 sur l'écran 6,5 pouces, pas le 1024 × 600 de `runtime.cfg` | Lu |
| Connecteurs | CAN/alimentation, antenne, **caméra** (multibroche, le seul port USB sort par ce faisceau), LVDS entrée et sortie | Photo |
| Référence du circuit imprimé | **Pas trouvée.** Il faut une photo de la carte | |

**Pas de prise TP** (touch panel) sur cette box, contrairement à une « 8368 XU » d'une autre marque ([manuel](https://manuals.plus/ae/1005007053904590)).

Console série de la puce principale (Lu) : `ttyS0`, 921600 bauds, root sans mot de passe. L'emplacement des pastilles est inconnu.
Niveau 3,3 V probable, à mesurer avant de brancher quoi que ce soit.

## Secours après un flash raté

D'après le [fil de référence](https://f30.bimmerpost.com/forums/showthread.php?t=1675929&page=598) de cette famille de box :

1. Mettre **`ISPBOOOT.BIN`** (trois O) sur une clé FAT32. **`GEMINI_PACK.BIN` ne marche pas pour ça.**
2. Débrancher l'alimentation de la box.
3. Tenir **BACK** et rebrancher, jusqu'à voir la progression.

Ce nom de fichier est bien présent dans le chargeur de ta box (Lu). Des utilisateurs disent avoir récupéré leur box ainsi, d'autres non.
Ton `ISPBOOOT.BIN` (91 104 256 octets, MD5 `41b2d363d12ca14c4790c6b14e2dd846`) a été comparé au dump : les partitions sont identiques.
C'est donc bien le fichier de secours de cette version. Garde-le sur une clé avant tout flash.

## DIP

Le microcontrôleur les lit et transmet le type de véhicule. Le firmware ne contient pas leur tableau, et les manuels en ligne se contredisent
(« 7 sur ON », « 6, 7, 8 sur ON », « 4 sur ON ») : seule compte l'étiquette de **ta** box. L'aide intégrée cite le DIP 8 pour le micro.
Alimentation coupée avant d'y toucher.

## Cartes de la même famille

Aucune photo de la version CIC trouvée. Deux cartes NBT du même concepteur sont photographiées recto verso dans le
[4e message du fil Andream](https://f30.bimmerpost.com/forums/showpost.php?p=25544319&postcount=4) : `GPBMW-1901-B` (2019) et `GPNBT-2001HB` (2020).
Vu dessus, à vérifier sur la tienne :

- **STM32F105RBT6** pour le CAN, avec un connecteur de programmation à 8 trous `J1` à côté.
- **U13**, 8 pattes, marquage lu « …3959 » : puce d'authentification Apple MFI337S3959, en I²C. Présente sur les deux.
- `CONN4`, `CONN5`, `CONN7` : trois rangées vides de 4 pastilles. Usage non marqué. Une console série est possible, à mesurer.
- `J2` + `U29` vides : entrée HDMI. Le connecteur 12 broches de 2019 est l'entrée vidéo « 360 IN » (VGA). Aucun des deux n'est tactile.
- Aucun emplacement marqué TP, CTP ou TOUCH.

Le [manuel CIC](https://www.automeedia.ee/media/automeedia-1/product/tooted/Carplay/BMW_carplay_AM/CIC%20carplay%20user%20manual.pdf) de cette famille cite la
R56 : prise « Camera » = USB, caméras avant et arrière, 12 V et masse. DIP pour l'écran 6,5 pouces : `00010000`.

## Sonder la box sans la flasher

Au branchement d'une clé USB, la box exécute en root `gemn_auto.sh` s'il est à la racine (Lu : `/etc/usb_action_8368-U`). Confirmé en vrai sur un autoradio de
la même plateforme ([eannon-x3-fw-reverse](https://github.com/galonga/eannon-x3-fw-reverse)), pas encore sur celle-ci.

[`tools/diag-usb/gemn_auto.sh`](../tools/diag-usb/gemn_auto.sh) s'en sert. Il relève des informations, puis interroge l'autoradio sur ses boutons. Il ne modifie rien dans la box :

1. Clé en FAT32, avec une table de partitions MBR. Copier `gemn_auto.sh` à la racine.
2. Contact mis, box démarrée et affichée : brancher la clé.
3. Attendre une minute, puis pendant deux minutes : tenir ◁ enfoncé cinq secondes, relâcher cinq secondes, tenir ▷ cinq secondes, et recommencer.
4. Attendre quatre minutes au total, puis rapporter `diag-1.txt` et `mcu.log` (écrit par le firmware d'origine). `diag-1.txt` doit finir par `FIN DES BOUTONS`.

### Console à distance

Si la clé contient aussi `code.txt` (au moins 8 caractères), le script ouvre une console root par telnet sur le port 2323, **uniquement sur le Wi-Fi de la box**.
Elle demande ce code, trois essais, puis se ferme au bout de deux heures ou à l'extinction. Rien n'est installé ; sans `code.txt`, rien n'est ouvert.

Pour s'y brancher : rejoindre le Wi-Fi de la box (le même mot de passe `88888888` que CarPlay, d'où le code en plus), puis `telnet <ip> 2323`. L'`ip` est écrite
dans `acces.txt` sur la clé. Le port USB de la box est un port hôte (pour le téléphone), donc un câble USB direct vers un PC ne crée pas de réseau ; le Wi-Fi est la voie simple.
Vérifié ici : le verrou du mot de passe (bon code → shell, trois erreurs → fermeture) et l'écoute de telnet sur la boucle locale. Le reste est à confirmer sur la box.

**Même mécanisme, même danger** : n'importe quelle clé contenant ce fichier commande la box. Sur l'appareil voisin, lire `/proc/tty/driver` ou l'état de `mcusrv`
a provoqué un redémarrage. Le script évite ces lectures.

## Touches du volant : l'autoradio réagit aussi

Constaté sur la voiture : avec la box affichée, la touche téléphone agit sur CarPlay **et** sur l'autoradio.

Lu dans `CMCU_G.bin` : le microcontrôleur relie deux bus CAN et recopie les trames de l'un à l'autre. L'option « Activer les touches du volant » (commande `0x33`)
lui fait lire `0x1D6` et `0x1F7`, **et** cesser de les recopier quand la box est affichée. Le filtre existe donc, mais ne produit pas l'effet voulu.

**Attention : Alexis indique que son faisceau n'est pas celui de ce manuel.** Ce qui suit décrit donc une box voisine, pas la sienne. La photo du faisceau
« CIC » de [son annonce](https://fr.aliexpress.com/item/1005001298158968.html) montre elle aussi plusieurs petites fiches étiquetées, noires et blanches, à torsades vertes. À identifier.

Sur la box voisine, le faisceau a des fiches CAN démontables ([manuel CIC de la même famille, page 5](https://www.automeedia.ee/media/automeedia-1/product/tooted/Carplay/BMW_carplay_AM/CIC%20carplay%20user%20manual.pdf)),
torsades verte et blanche :

| Fiche | Rôle déduit du schéma |
|---|---|
| B | CAN de l'autoradio (étiquette lisible en partie : « 主机 Can », CAN de l'unité principale) |
| D | simple boucle : branchée sur B, elle relie l'autoradio directement à la voiture |
| A | second port CAN de la box |
| C | câble de la molette |

- **Méthode 1, par défaut** : A sur C, D sur B. La box ne filtre que la molette, l'autoradio reçoit tout le reste. C'est l'effet constaté.
- **Méthode 2** : A sur B, câble de molette retiré et molette rebranchée d'origine, mêmes DIP. La box se retrouve entre la voiture et l'autoradio, et son filtre du
  volant devrait alors agir.

**À vérifier** : que ce faisceau a bien ces fiches, et laquelle des méthodes est en place. En méthode 2, une box en panne ou débranchée coupe l'autoradio du bus CAN.
Autre inconnue : la lecture des boutons ◁ ▷ émet toujours sur le même port de la box, qui n'est peut-être pas celui de l'autoradio dans cette méthode.

## Tactile

La box n'a pas de prise pour une dalle, et son seul port USB est pris et encastré. Rien n'a été essayé.

**Le fabricant a prévu le tactile, au moins sur une version plus récente.** Les images de [l'annonce](https://fr.aliexpress.com/item/1005001298158968.html)
(« CIC System Information ») montrent à l'arrière deux connecteurs à 6 contacts environ, **« TP »** et **« UART »**, à côté des DIP. La box d'Alexis n'a pas de
prise TP. Si sa carte est la même, un emplacement vide peut exister à cet endroit : à regarder en priorité au démontage. Brochage non publié.
Le pilote Goodix du firmware correspond probablement à cette prise. Des acheteurs de la version EVO signalent toutefois que le tactile ne marche pas chez eux.
L'[Ampire LDS-CIC-MINI](https://pdf.ampire.de/ampire/LDS-CIC-MINI_englisch.pdf), autre fabricant, a aussi une prise « TOUCH ».

La box a deux bus I²C (Lu) :

| Bus | Broches | Utilisé par |
|---|---|---|
| 0 | contrôleur matériel `I2CM0` | puce Apple, adresse 0x11 |
| 1 | GPIO 90 (SCL) et 93 (SDA) | pilote Goodix, adresse 0x5D, INT = GPIO 91, RST = GPIO 92 |

1. **Bus 0, à la puce Apple (la plus prometteuse).** Ses pattes, ou mieux ses résistances de rappel, donnent un accès soudable au bus. Brochage de la
   MFI337S3959 : 1 masse, 2 SDA, 6 SCL, 7 RST, 8 alimentation ([source](https://www.scribd.com/document/788716746/MFI337S3959), à recouper au multimètre).
   Une GT911 (0x5D ou 0x14) n'entre pas en conflit d'adresse. Le pilote d'origine ne regarde pas ce bus : `miniui` devrait lire la dalle par `/dev/i2c-0`,
   sans INT ni RST. **Risque : perturber ce bus empêche CarPlay de s'authentifier.** Pour aller jusqu'à l'écran, un circuit de prolongation I²C isole le câble.
2. **Bus 1, celui du pilote.** Rien à programmer, mais il faut retrouver les GPIO 90 à 93 sur la carte. SCL et SDA se déplacent dans `runtime.cfg`, pas INT et RST.
   Repères : GPIO 86 = allumage de la dalle, 87 = alimentation USB, 52 = Wi-Fi, 53 = Bluetooth.
3. **Par Wi-Fi.** Module 5 GHz (type ESP32-C5) derrière le compteur, sans câble vers la box. Écarté pour l'instant.

Dalle d'origine : 6,5 pouces, 143,4 × 79,3 mm si c'est le format courant (à mesurer). La dalle tactile se glisserait entre l'écran et le compteur :
ne rien acheter avant d'avoir mesuré la place.

## Écran de la R56

La dalle est rectangulaire, mais le compteur rond posé dessus cache les coins. Mesuré sur trois photos, le rayon visible vaut 1,66 à 1,75 fois la
demi-hauteur de l'écran. En coordonnées 1024 × 600, cela donne une ellipse centrée de demi-axes 466 et 496 (valeur prudente), réglable dans
Réglages > Forme du cadran. Tous les menus tiennent dedans. CarPlay a ses propres marges (« Scrap ») dans les réglages d'origine.

## Données de la voiture

| Donnée | Trame | Confiance sur R56 |
|---|---|---|
| Régime | 0x0AA | trame attestée ([projet R56](https://github.com/PogonoR/R56_CAN_ReverseEngineering)) |
| Vitesse | 0x1A0, 12 bits, 0,1 km/h | trame attestée, échelle E90 ([forum](https://www.bimmerforums.com/forum/showthread.php?2298830-E90-Can-bus-project-%28E60-E65-E87-%29%2Fpage9=&p=30910392)) |
| Température moteur | 0x1D0 | trame attestée, échelle à vérifier |
| Extérieur, carburant, autonomie, batterie | 0x2CA, 0x330, 0x3B4 | connues sur E90 seulement |

Racelogic liste pour la R56 : régime, vitesse, températures, carburant, batterie, angle volant, pression d'admission, frein
([PDF](https://www.racelogic.co.uk/_downloads/vbox/Vehicles/Other/Docs/Mini-(R56)%202006-2016.pdf)), sur le bus à 500 kbit/s, absent de la prise OBD.
La donnée existe donc dans la voiture. **Le microcontrôleur sait la transmettre** (Lu dans `CMCU_G.bin`), mais seulement si on la demande :

- `FF 55 0A FB` + identifiant sur 4 octets + 4 zéros + somme de contrôle : s'abonner (8 identifiants au plus, 0 = tout effacer).
- Chaque trame reçue revient en message `0xFC`, que `mcusrv` passe déjà à l'interface. Le firmware d'origine ne demande que `0x663`.

`miniui` fait cette demande quand la page Ma MINI est affichée (`canpoll.h`), pour une trame rapide et une lente à la fois : la file d'envoi du
microcontrôleur n'a que 10 places, partagées avec la molette. Il n'émet rien sur le bus CAN de la voiture.
**À vérifier** : que ces trames passent bien sur le bus auquel la box est branchée, et leurs échelles.

L'interface n'affiche que ce qui arrive réellement.

## Boutons ◁ ▷ de l'autoradio

L'autoradio de la R56 LCI est un **CHAMP2**, pas un CIC. Ses boutons sont sur sa propre façade : aucun relevé trouvé ne montre leur appui sur le bus CAN.
Mais on peut le lui **demander**, par le diagnostic BMW ([fonctions du CHAMP2](https://emdzej.github.io/ediabasx-docs-sgbd/sgbd/champ2/), `STATUS_TASTE`) :

| | |
|---|---|
| Question | trame `0x6F4` : `63 03 22 D0 13` (autoradio = adresse 0x63, donnée 0xD013) |
| Réponse attendue | trame `0x663` : `F4 04 62 D0 13 xx` |
| `xx` | 0 = rien, 4 = ◁, 5 = ▷, 3 = Entertainment, 0x13 = Mode |

La box sait déjà faire les deux (Lu) : commande `0xFC` du microcontrôleur pour émettre, et abonnement d'origine à `0x663`. Le firmware s'en sert au démarrage
pour lire deux autres données (0xD05E, 0xD0DD). Dans CarPlay, `KnobManager::onKeyEvent` avec la touche 12 = suivant, 11 = précédent (Lu).

**À vérifier sur la voiture** : que ce CHAMP2 réponde hors session de diagnostic, qu'un appui bref ne soit pas manqué, et que les questions s'arrêtent avec
l'affichage de la box, pour ne pas garder l'autoradio éveillé. Contrairement à la page Ma MINI, cette fonction **émet** sur le bus CAN, en lecture seulement.
Confirmé par Alexis sur la voiture : suivant, précédent, téléphone et commande vocale **au volant** agissent bien sur la box.
Plan B : relier la sortie série de la façade à un petit module. Protocole connu pour le CIC seulement ([source](https://github.com/superwofy/E9X-M-CAN-Integration-Module)).
