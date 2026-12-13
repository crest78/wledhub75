# WLED pour le panneau LED de Claudy

Version **WLED** du panneau de Claudy : les 3 dalles P3 64×64 HUB75 côte à côte
(192 × 64 pixels), pilotées par l'ESP32-S3 N16R8 et l'adaptateur Seengreat V2.2.
C'est une **alternative** au firmware maison
([dalle-led-](https://github.com/crest78/dalle-led-), `firmware/panneau`), qui reste
le firmware principal : visage de Claudy, Pixel le chat, répliques, Pong…

Avec WLED, tu as à la place les ~180 effets de WLED, l'appli WLED sur le téléphone,
Home Assistant, les playlists, les minuteries… et, grâce au usermod
`claudy_humeur` de ce dépôt, le panneau **suit quand même l'humeur de Claudy** par
ESP-NOW (une humeur = un preset WLED).

## Matériel (le même que pour le firmware maison)

| | |
|---|---|
| Dalles | 3 × P3-6464-32S-V1.0, 64×64, 1/32 scan, drivers DP5125D + décodeur TC7262 |
| Carte | ESP32-S3-DevKitC-1 **N16R8** (16 Mo flash, 8 Mo PSRAM octale) |
| Adaptateur | Seengreat RGB Matrix Adapter Board (E) **V2.x** (V2.2) |
| Alim | 5 V séparée pour les dalles (boîtier d'alim partagé) |

Brochage (déjà intégré à WLED sous le nom `SEENGREAT_V2_S3_PINOUT`, identique
à `config_panneau.h` du firmware maison) :

| R1 | G1 | B1 | R2 | G2 | B2 | A | B | C | D | E | LAT | OE | CLK |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 18 | 8 | 17 | 16 | 1 | 15 | 7 | 48 | 6 | 47 | 2 | 21 | 4 | 5 |

## Pourquoi WLED 16.0.1 (et pas WLED-MM)

* **WLED 16** (le WLED officiel) gère le HUB75 en standard depuis la 16.0.0 ; la
  16.0.1 corrige les dalles chaînées et retire la limite 64×64 sur les cartes à
  PSRAM. Elle contient **déjà le brochage Seengreat V2 pour S3** : rien à modifier
  dans WLED. Les 3 dalles 64×64 (192×64 = 12 288 pixels) restent en couleurs 24 bits
  sur un S3 avec PSRAM.
* Elle a aussi le « crochet » ESP-NOW pour les usermods (`onEspNowMessage`), qui
  permet de recevoir les messages de Claudy. **WLED-MM** (MoonModules, version
  14.7) ne l'a pas, et n'a pas le brochage Seengreat : il faut patcher son code
  (voir plus bas, ton fork `crest78/WLED-MM`).

## Compiler et flasher

Il faut **VS Code + PlatformIO** (ou `pip install platformio`), **git** et
**Node.js** (pour construire l'interface web de WLED).

```bash
git clone https://github.com/crest78/wledhub75
cd wledhub75
./outils/preparer.sh          # Windows : outils\preparer.bat
cd WLED
npm ci                        # une seule fois
pio run -t upload             # compile et flashe (env claudy_s3_seengreat_v2)
```

`preparer` télécharge WLED **v16.0.1** dans `./WLED` (ignoré par git), y copie
`platformio_override.ini` et `usermods/claudy_humeur`, et vérifie que cette version
de WLED connaît bien le brochage Seengreat. Les fichiers de WLED ne sont pas
modifiés. Dans VS Code, ouvre le dossier `WLED`, puis PlatformIO > env
`claudy_s3_seengreat_v2` > Upload.

Premier flash : si la carte ne se laisse pas flasher, maintiens **BOOT**, appuie
sur **RESET**, relâche BOOT. Le DevKitC-1 a deux prises USB : les deux flashent ; les
messages de WLED (`pio device monitor`) sortent sur la prise **USB** (native).

## Premier démarrage

1. Sans Wi-Fi configuré, WLED ouvre son propre Wi-Fi **Claudy-Panneau** (mot de
   passe `wled1234`). Connecte-toi, puis va sur `http://4.3.2.1`.
2. **Config > WiFi Setup** : ta box (ou rien, voir ESP-NOW plus bas), et coche
   **Enable ESP-NOW**.
3. **Config > LED Preferences**, sortie LED 1 :
   * Type : **HUB75 (Half Scan)** (tes dalles sont en 1/32 = « half scan » ; *Quarter
     Scan* est pour les dalles d'extérieur 1/16 et brouillerait l'image)
   * Panel (width x height) : **64** × **64**
   * No. of Panels : **3**
   * rows x cols : **1** × **3**
   * Color order : **RGB** (si rouge et bleu sont inversés : **BGR**)
   * **Reversed : décoché** (c'est la phase d'horloge ; décoché = `clkphase false`,
     le bon réglage pour les DP5125D)
   * Enregistre, puis **redémarre** (Config > Reboot) : WLED reste noir tant
     qu'on n'a pas redémarré après un changement HUB75.
4. **Config > 2D Configuration** : Strip or panel = **2D Matrix**, une seule matrice
   de **192 × 64** (1 panneau, sans serpentin), Save.
5. **Config > Security & Updates > Restore presets** : charge
   [`presets/presets_claudy.json`](presets/presets_claudy.json).
6. Luminosité : la limite de courant de WLED (ABL) **ignore** le HUB75. Garde la
   luminosité vers 40/255 (comme le firmware maison) ; une dalle tout en blanc à fond
   tire ~4 A, donc ~12 A pour les trois.

## L'humeur de Claudy par ESP-NOW

Le usermod `claudy_humeur` écoute les messages que le robot envoie déjà au panneau
(`claudy_messages.h`, révision 3, copie identique de `firmware/commun/` de
Claudy-robot) et applique des presets :

| Message reçu | Preset |
|---|---|
| humeur neutre, content, triste, fâché, surpris, endormi, curieux | **1** à **7** |
| scène horloge, aquarium, jeu, message, fête, auto | **11** à **16** |
| fête Noël, Saint-Nicolas, Nouvel an, Saint-Valentin, Halloween, anniversaire | **21** à **26** |
| scène « message » | preset 14, puis le texte reçu défile (effet Scrolling Text) |
| luminosité (dans le message d'humeur) | luminosité de WLED |
| heure (télécommande) | heure de WLED, si elle n'a pas déjà mieux (NTP) |

* Pendant une scène (horloge, aquarium…), l'humeur est retenue et n'apparaît qu'au
  retour sur la scène « visage ».
* Les presets se changent comme tu veux dans WLED : seuls leurs **numéros**
  comptent. Les numéros de départ (1, 10, 20) se règlent dans **Config >
  Usermods > ClaudyHumeur**.
* WLED ne sait pas dessiner le visage de Claudy ni Pixel : les humeurs sont des
  ambiances (couleurs et effets). Le Pong n'existe pas dans WLED (le preset 13 est un
  effet « jeu »).
* **Info** (le bouton ⓘ de WLED) affiche le nombre de messages de Claudy reçus.
* `usermods/claudy_humeur/claudy_messages.h` est une **copie** : la référence est
  `firmware/commun/` de Claudy-robot (`CLAUDY_MESSAGES_REVISION` 5). Si le format
  humeur (0xC1), heure (0xC4) ou panneau (0xC7) change là-bas, recopie-le ici.

**Le canal Wi-Fi, point important.** Tous les ESP32 de Claudy parlent ESP-NOW sur
le canal `CLAUDY_CANAL_ESPNOW` (**11** depuis la révision 5 : le canal de la box). Si WLED est connecté à ta box,
ESP-NOW utilise le canal de la box. Trois solutions :

1. régler la box sur le **canal 1** (le plus simple) ;
2. ou ne pas connecter WLED à la box : il reste sur son Wi-Fi Claudy-Panneau, qu'il
   faut mettre sur le canal 1 (Config > WiFi Setup > AP channel) ;
3. ou mettre le canal de la box dans `CLAUDY_CANAL_ESPNOW` dans `claudy_messages.h`,
   **dans les trois dépôts** (Claudy-robot = référence), et reflasher le robot et les
   yeux.

## WLED ou firmware maison : peuvent-ils cohabiter ?

**Pas en même temps sur la même carte** : les deux pilotent les dalles avec le même
DMA. On choisit en flashant l'un ou l'autre ; on passe de l'un à l'autre en
reflashant (aucun réglage de l'un n'abîme l'autre). Avec le usermod, la cohabitation
se fait **côté robot** : Claudy envoie les mêmes messages, et le panneau y réagit
qu'il tourne sous WLED (presets) ou sous le firmware maison (visage animé).

Pour avoir les deux pour de vrai, il faudrait un 2e ESP32-S3 et un 2e jeu de dalles.

## Ton fork WLED-MM

Les réglages d'origine de ton fork `crest78/WLED-MM` ne pouvaient pas marcher :
l'environnement `esp32s3dev_16MB_PSRAM_opi` n'existe pas dans WLED-MM, et WLED-MM ne
connaît pas `SEENGREAT_V2_S3_PINOUT` (les dalles auraient été pilotées sur les broches
par défaut 1, 2, 42…). Une PR sur ce fork ajoute le brochage et un environnement
correct (`esp32s3_seengreat_v2`, basé sur `esp32S3_16MB_PSRAM_M_HUB75`), si tu
veux essayer WLED-MM (sans le usermod Claudy). Dans WLED-MM, les réglages LED sont
un peu différents : type **Hub75Matrix 64x64**, longueur de chaîne **3**,
« Reversed » décoché, puis 2D Configuration en 192 × 64 comme ci-dessus.

## Retour en arrière

* Pour revenir au firmware maison : flashe-le comme d'habitude depuis
  `dalle-led-/firmware/panneau` (`pio run -e visage -t upload`).
* Pour jeter la version WLED : supprime le dossier `WLED/`. Rien d'autre n'est touché.

## Sources

* Documentation HUB75 de WLED : <https://kno.wled.ge/advanced/HUB75/>
* WLED 16.0.1 : <https://github.com/wled/WLED/releases>, brochages dans
  `wled00/bus_manager.cpp`
* Seengreat RGB Matrix Adapter Board (E) : <https://seengreat.com/wiki/186/rgb-matrix-adapter-board-e>
