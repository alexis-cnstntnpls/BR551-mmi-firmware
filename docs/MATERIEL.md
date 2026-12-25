# Matériel : ce qu'on sait, et d'où ça vient

**Lu** = trouvé dans ton firmware. **Web** = trouvé en ligne. **À vérifier** = personne ne l'a confirmé sur ta box.

## La box

| | | Source |
|---|---|---|
| Puce principale | Sunplus SPHE8368-U : Cortex-A7, 128 Mo de DDR2 intégrée, boîtier eLQFP-128, écran TTL/LVDS/MIPI | [Sunplus](https://w3.sunplus.com/products/sphe8368-U.asp) |
| « XU » | Nom de la carte de référence Sunplus (`8368-xu`, `5_xu_demo`), pas de la puce | Lu |
| Micrologiciel | client `BR551`, produit `X_0004_000b_`, SDK 13.0.1 | Lu |
| Microcontrôleur | Séparé : il lit le CAN et les DIP, et parle à Linux en série à 115200 bauds. Un STM32F105 a été vu sur une box cousine | Lu / [forum](https://f30.bimmerpost.com/forums/showthread.php?t=1675929&page=23) |
| Référence du circuit imprimé | **Pas trouvée.** Il faut une photo de la carte | |

Le manuel d'une « 8368 XU » d'une autre marque cite ces connecteurs : CAN/alimentation, antenne, caméra, LVDS entrée, LVDS sortie,
HD, **TP**, **UART**, DIP ([manuel](https://manuals.plus/ae/1005007053904590)). Regarde si la tienne a une prise **TP** (touch panel).

Console série de la puce principale (Lu) : `ttyS0`, 921600 bauds, root sans mot de passe. L'emplacement des pastilles est inconnu.
Niveau 3,3 V probable, à mesurer avant de brancher quoi que ce soit.

## Secours après un flash raté

D'après le [fil de référence](https://f30.bimmerpost.com/forums/showthread.php?t=1675929&page=598) de cette famille de box :

1. Mettre **`ISPBOOOT.BIN`** (trois O) sur une clé FAT32. **`GEMINI_PACK.BIN` ne marche pas pour ça.**
2. Débrancher l'alimentation de la box.
3. Tenir **BACK** et rebrancher, jusqu'à voir la progression.

Ce nom de fichier est bien présent dans le chargeur de ta box (Lu). Des utilisateurs disent avoir récupéré leur box ainsi, d'autres non.
**Demande `ISPBOOOT.BIN` pour ta box au vendeur avant tout flash.** N'utilise pas celui d'un autre modèle.

## DIP

Le microcontrôleur les lit et transmet le type de véhicule. Le firmware ne contient pas leur tableau, et les manuels en ligne se contredisent
(« 7 sur ON », « 6, 7, 8 sur ON », « 4 sur ON ») : seule compte l'étiquette de **ta** box. L'aide intégrée cite le DIP 8 pour le micro.
Alimentation coupée avant d'y toucher.

## Tactile

Le firmware charge déjà un pilote Goodix GT9xx et lit la configuration dans la dalle. Broches de la puce (Lu, `touch-driver.ko` et `runtime.cfg`) :

| Dalle | Puce |
|---|---|
| SCL | GPIO 90 |
| INT | GPIO 91 |
| RST | GPIO 92 |
| SDA | GPIO 93 |
| VCC, GND | 3,3 V probable, à mesurer |

Adresse I²C 0x5D. Si la box a une prise TP, ces quatre signaux y arrivent sans doute, dans un ordre à relever au multimètre.
Sinon il faut souder sur la carte.

**Dalle** : capacitive 6,5 pouces, contrôleur **GT911**, nappe 6 broches, verre transparent sans cadre.
[Modèle 155 × 88 mm, 26 € environ](https://fr.aliexpress.com/item/10000282031951.html). Mesure d'abord la zone visible de ton écran et la place
derrière le cache. Prends une carte d'adaptation 6 broches et des fils courts. Une dalle USB multipoint ne marchera pas : il manque `hid-multitouch`.

Ordre conseillé : photo de la carte, repérage de la prise TP, mesure, puis seulement achat.

## Données de la voiture

| Donnée | Trame | Confiance sur R56 |
|---|---|---|
| Régime | 0x0AA | trame attestée ([projet R56](https://github.com/PogonoR/R56_CAN_ReverseEngineering)) |
| Vitesse | 0x1A0, 12 bits, 0,1 km/h | trame attestée, échelle E90 ([forum](https://www.bimmerforums.com/forum/showthread.php?2298830-E90-Can-bus-project-%28E60-E65-E87-%29%2Fpage9=&p=30910392)) |
| Température moteur | 0x1D0 | trame attestée, échelle à vérifier |
| Extérieur, carburant, autonomie, batterie | 0x2CA, 0x330, 0x3B4 | connues sur E90 seulement |

Racelogic liste pour la R56 : régime, vitesse, températures, carburant, batterie, angle volant, pression d'admission, frein
([PDF](https://www.racelogic.co.uk/_downloads/vbox/Vehicles/Other/Docs/Mini-(R56)%202006-2016.pdf)), sur le bus à 500 kbit/s, absent de la prise OBD.
La donnée existe donc dans la voiture. **Reste à savoir si le microcontrôleur la transmet** : c'est ce que dira `mcu.log`.
L'interface n'affiche que ce qui arrive réellement.
