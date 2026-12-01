# Carte STM32L475 IoT Node : capteurs → Wi-Fi → MQTT → Node-RED → Firebase

Mini-projet du cours « Réseaux Locaux et IoT » — Département Génie Électrique, ENIT
Encadrant : Pr Khaled Jelassi — Réalisé par : Oumaya BENSEDRINE | Hela HAMOUDA

## Objectif

Transformer la carte **B-L475E-IOT01A** en objet connecté : lire les capteurs, contrôler les
mesures, les dater, les publier en MQTT, les afficher sur un tableau de bord et les archiver
dans une base cloud.

La carte ne peut pas écrire directement dans Firebase : la pile TLS qu'exige HTTPS est hors
de portée du module Wi-Fi. La carte publie donc en clair en MQTT vers un broker du réseau
local, et c'est le PC qui fait passerelle vers la base.

## Architecture

```
Capteurs ──I2C2──► STM32L475 ──SPI3──► Wi-Fi ──MQTT/TCP 1883──► Mosquitto (PC)
(HTS221, LSM6DSL,     4 MHz           ISM43362                        │
 LIS3MDL)                │                 │                          ├──► Node-RED ──► tableau de bord /ui
                         │                 └──UDP 123──► pool.ntp.org │         └──HTTPS──► Firebase (1 / 10 s)
                         └──USART1──► PuTTY (115200)                  └──► mosquitto_sub (autre PC)
```

| Élément | Protocole |
|---|---|
| Capteurs → microcontrôleur | I2C (PB10 / PB11) |
| Microcontrôleur → module Wi-Fi | SPI3 (pilote ES-WIFI) |
| Carte → serveur de temps | NTP sur UDP 123 (socket 1) |
| Carte → broker | MQTT 3.1.1 sur TCP 1883 (socket 0) |
| Broker → Node-RED → Firebase | MQTT puis HTTPS (API REST) |

## Matériel et logiciels

Carte B-L475E-IOT01A (Cortex-M4, 1 Mo Flash, 128 ko SRAM), capteurs HTS221 (`0x5F`),
LSM6DSL (`0x6A`) et LIS3MDL (`0x1E`), module Wi-Fi Inventek ISM43362.
STM32CubeIDE, PuTTY, Mosquitto 2.x, Node-RED + `node-red-dashboard`, Firebase Realtime
Database.

Horloge système : MSI à 4 MHz, sans PLL. Le facteur limitant est la latence du réseau, pas
le processeur, et une fréquence basse réduit la consommation.

## Pour reproduire

Trois valeurs à remplacer :

| Où | Quoi |
|---|---|
| `firmware/Core/Src/main.c` | `WIFI_SSID` et `WIFI_PASSWORD` (valeurs factices dans le dépôt) |
| `main.c` → `BROKER_IP`, et nœud MQTT de Node-RED | IPv4 du PC qui héberge Mosquitto (`ipconfig`) |
| Nœud `http request` de Node-RED | URL de votre base Firebase |

Côté PC broker, Mosquitto 2.x n'écoute que sur `127.0.0.1` par défaut. Dans
`mosquitto.conf` :

```
listener 1883 0.0.0.0
allow_anonymous true
```

puis ouvrir le port 1883 en entrée dans le pare-feu.

## Les étapes du projet

1. **Capteurs (I2C2).** Pilotes écrits à partir des datasheets, sans BSP. Identification par
   `WHO_AM_I` (`0xBC`, `0x6A`, `0x3D`), puis lecture. La température du HTS221 est obtenue
   par interpolation entre les deux points d'étalonnage usine lus dans le capteur.
2. **Wi-Fi.** Pilote ES-WIFI de ST. `MX_SPI3_Init()` est mis en commentaire : le pilote
   initialise le bus lui-même, le garder provoque une double initialisation.
3. **Horodatage.** La RTC repart à l'an 2000 à chaque démarrage. La carte résout
   `pool.ntp.org`, interroge le serveur en UDP et convertit l'estampille en temps Unix UTC,
   puis l'incrémente localement.
4. **MQTT.** Aucune bibliothèque disponible sous CubeIDE : les trames CONNECT et PUBLISH
   sont construites octet par octet sur une connexion TCP. Un topic unique,
   `stm32/capteurs`, et un message JSON par seconde :

   ```json
   {"ts":1795776646,"temp":27.74,"acc":[0.00,0.00,1.03],"gyro":[0.3,-0.4,0.1],"mag":[0.22,-0.45,0.40]}
   ```

   Si la publication échoue, la connexion est fermée puis rouverte au tour suivant.
5. **Node-RED.** Un nœud `mqtt in`, une fonction qui découpe le message en cinq sorties
   (jauge de température et trois graphes X/Y/Z), tableau de bord sur `/ui`.
6. **Firebase.** Un nœud `delay` limite à une mesure toutes les 10 s, une fonction ajoute la
   date de réception, un nœud `http request` écrit par POST sur l'API REST. Chaque entrée
   porte `ts` (instant de la mesure) et `recu_le` (instant de l'écriture).

## Contrôle des mesures

Trois niveaux :

- `WHO_AM_I` à l'initialisation : un capteur absent ou mal adressé est détecté avant toute
  lecture ;
- drapeau `TDA` du HTS221 avant chaque lecture, pour ne pas récupérer une valeur périmée ;
- contrôle structurel du JSON dans Node-RED, avant affichage et avant archivage.

Un filtre de plausibilité sur la carte (plage physique, saut maximal) reste à ajouter.

## Test

1. Vérifier que Mosquitto écoute : `netstat -an | findstr 1883` → `0.0.0.0:1883 LISTENING`.
2. Flasher la carte. PuTTY affiche les capteurs, l'adresse IP, le timestamp NTP,
   `MQTT: connecte au broker !` puis une mesure par seconde.
3. Depuis un autre PC : `mosquitto_sub -h <IP broker> -t stm32/capteurs -v`.
4. Node-RED déployé, nœud MQTT au vert, tableau de bord sur `http://localhost:1880/ui`.
5. Firebase : une entrée toutes les 10 secondes sous `capteurs`.

## Résultats

La chaîne complète fonctionne en continu. Au repos l'accéléromètre indique environ 1 g sur
l'axe Z et 0 sur X et Y, ce qui valide la conversion ; le gyroscope atteint ±170 dps lors
des manipulations ; la température se situe vers 27–28 °C, le capteur étant échauffé par la
carte. Les mesures reçues par l'autre PC sont identiques à celles de PuTTY.

