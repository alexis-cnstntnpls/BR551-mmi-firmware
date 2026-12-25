# Matériel : ce qu'on sait, et d'où ça vient

**Lu** = trouvé dans ton firmware. **Web** = trouvé en ligne. **À vérifier** = personne ne l'a confirmé sur ta box.

## La box

| | | Source |
|---|---|---|
| Puce principale | Sunplus 8368, Cortex-A7, boîtier eLQFP-128. Deux puces possibles, à départager par le marquage : | |
| → SPHE8368-U | 128 Mo de DDR2 intégrée, LVDS simple ou MIPI. Le firmware est compilé dans un dossier `8368-U` | [Sunplus](https://w3.sunplus.com/products/sphe8368-U.asp) / Lu |
| → SPHE8368-XU (`-2U`, `-4U`) | 256 ou 512 Mo de DDR3 intégrée, LVDS double. La configuration des broches s'appelle `5_xu_demo` | [Sunplus](https://w3.sunplus.com/products/sphe8368-XU.asp) / Lu |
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

## Tactile

La box n'a pas de prise pour une dalle, et son seul port USB est pris et encastré. Aucune de ces pistes n'a été essayée.

**Rien n'indique que le fabricant ait prévu le tactile sur cette box.** Aucun manuel trouvé n'en parle, et deux acheteurs de la version EVO, dont la voiture a
un écran tactile, signalent qu'il ne marche pas ([avis de l'annonce](https://fr.aliexpress.com/item/1005001298158968.html)). Le pilote Goodix vient
plutôt du kit de développement Sunplus. Schéma, brochage de la puce et photo de cette carte : introuvables en ligne. Le plus proche est la section
« Internals (PCB) » du [fil Andream](https://f30.bimmerpost.com/forums/showthread.php?t=1675929), box de la même famille (à ouvrir soi-même, le forum refuse les robots).

À titre de comparaison, l'interface Ampire LDS-CIC-MINI, faite pour les MINI CIC, porte une prise « TOUCH »
([schéma](https://pdf.ampire.de/ampire/LDS-CIC-MINI_englisch.pdf)). Son brochage n'y est pas donné et rien ne prouve que sa carte ressemble à celle-ci.

1. **Par Wi-Fi (la plus propre).** Une dalle capacitive et un petit module placés derrière le compteur, alimentés sur place. Le module rejoint le
   Wi-Fi de CarPlay et envoie les appuis à `miniui`, qui les rejoue : aucun câble jusqu'à la box. Ce réseau est en **5 GHz, canal 36 ou 149, WPA2**,
   avec adresses automatiques (Lu) : il faut donc un module 5 GHz comme l'ESP32-C5, pas un ESP32 courant.
   À vérifier : que ce Wi-Fi reste allumé hors CarPlay sans fil, et le délai ressenti.
2. **Par le bus CAN.** Le firmware sait déjà recevoir des appuis du microcontrôleur (message série de type 5 : état, X et Y sur 12 bits), mais
   `CMCU_G.bin` n'en envoie jamais. Il faudrait passer par le relais de trames décrit plus bas, et émettre sur le bus de la voiture. Déconseillé.
3. **En I²C, par soudure.** Pilote Goodix GT9xx déjà chargé, adresse 0x5D : SCL GPIO 90, INT GPIO 91, RST GPIO 92, SDA GPIO 93 (Lu). Pattes
   inconnues et très fines, et un câble à tirer jusqu'à l'écran. SCL et SDA se changent dans `runtime.cfg` (`i2c_gpio_scl`, `i2c_gpio_sda`), donc
   d'autres GPIO plus accessibles conviendraient ; INT et RST sont fixés dans le pilote. Repères connus sur la carte : GPIO 86 = allumage de la dalle,
   87 = alimentation USB, 52 = Wi-Fi, 53 = Bluetooth.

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
