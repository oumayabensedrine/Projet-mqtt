# Projet MQTT : chaîne IoT STM32L475

Mini-projet du module **Réseaux Locaux et IoT**, ENIT, 3AGE1, 2026/2027.

**Réalisé par :** Oumaya BENSEDRINE, Hela HAMOUDA
**Encadrant :** Prof. Khaled JELASSI

## Description
La carte B-L475E-IOT01A acquiert la température (HTS221), l'accélération
et le gyroscope (LSM6DSL) et le champ magnétique (LIS3MDL), puis publie
un message JSON chaque seconde en MQTT. Node-RED affiche les mesures
sur un tableau de bord et les archive dans Firebase Realtime Database.

## Architecture
Capteurs (I2C) → STM32L475 → Wi-Fi ISM43362 (SPI3) → Mosquitto (TCP 1883)
→ Node-RED → Dashboard + Firebase

## Contenu du dépôt
- `stm32/` : projet STM32CubeIDE (pilotes HAL, client MQTT, NTP)
- `nodered/flows.json` : flux Node-RED
- `docs/` : rapport et captures

## Mise en route
1. Installer Mosquitto avec `listener 1883 0.0.0.0` et `allow_anonymous true`
2. Lancer Node-RED et importer `nodered/flows.json`
3. Dans `main.c`, renseigner `WIFI_SSID`, `WIFI_PASSWORD` et `BROKER_IP`
4. Compiler et flasher avec STM32CubeIDE
5. Dashboard : http://localhost:1880/ui

## Format du message (sujet `stm32/capteurs`)
{"ts":1795776646,"temp":27.74,"acc":[0.00,0.00,1.03],
"gyro":[0.3,-0.4,0.1],"mag":[0.22,-0.45,0.40]}
