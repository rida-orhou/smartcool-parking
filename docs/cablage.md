# Cablage et premier test du materiel

## Broches ESP32 (telles que dans `firmware/smartcool/smartcool.ino`)

| Composant | Broche composant | ESP32 | Remarque |
|---|---|---|---|
| HC-SR04 place 1 | TRIG / ECHO | GPIO 5 / GPIO 34 | ECHO via diviseur 1 kΩ / 2 kΩ |
| HC-SR04 place 2 | TRIG / ECHO | GPIO 18 / GPIO 35 | ECHO via diviseur 1 kΩ / 2 kΩ |
| HC-SR04 place 3 | TRIG / ECHO | GPIO 19 / GPIO 32 | ECHO via diviseur 1 kΩ / 2 kΩ |
| HC-SR04 (x3) | VCC / GND | 5V (VIN) / GND | alimentes en 5 V |
| LED rouges 1-2-3 | anode (+220 Ω) | GPIO 13 / 14 / 27 | cathode a GND |
| LED vertes 1-2-3 | anode (+220 Ω) | GPIO 26 / 25 / 33 | cathode a GND |
| DHT22 | DATA | GPIO 4 | VCC 3.3V, pull-up 10 kΩ si capteur nu (deja sur module) |
| Servo SG90 (barriere) | signal (orange) | GPIO 23 | rouge 5V, marron GND |
| Relais ventilateur | IN | GPIO 16 | VCC 5V ; ventilateur sur COM / NO |
| Capteur IR entree | OUT | GPIO 36 (VP) | actif a l'etat bas |

**Diviseur ECHO** (le HC-SR04 sort 5 V, l'ESP32 accepte 3.3 V max) :
`ECHO ── 1 kΩ ──┬── GPIO ESP32` puis `┴── 2 kΩ ── GND`.

**Masse commune** : tous les GND (ESP32, capteurs, servo, relais) relies ensemble.
Si le servo fait redemarrer l'ESP32, l'alimenter par une source 5 V separee (GND commun).

## Checklist du premier test

1. **Bibliotheques Arduino** : PubSubClient, DHT sensor library (+ Adafruit Unified Sensor),
   ESP32Servo, ArduinoJson. Carte : *ESP32 Dev Module*.
2. **IP du PC** : `ipconfig`, adresse IPv4 de la carte Wi-Fi (meme reseau que l'ESP32).
3. **Mosquitto** : double-cliquer sur `mosquitto/demarrer-mosquitto.bat` (ouvre les ports 1883 et 8883
   dans le pare-feu, demarre Mosquitto avec `mosquitto/mosquitto.conf` et affiche l'IP du PC).
   L'utilisateur `esp32` doit exister : `mosquitto_passwd "C:\Program Files\mosquitto\passwd" esp32`.
4. **secrets.h** : Wi-Fi, `MQTT_HOST` = IP du PC, `MQTT_PORT 1883`, `MQTT_TLS 0`, mot de passe `esp32`.
5. **Televerser**, ouvrir le moniteur serie a 115200 : attendre `WiFi OK` puis `MQTT... connecte`.
   Un `code=5` veut dire mauvais utilisateur ou mot de passe ; `code=-2` : IP, port ou pare-feu.
6. **Tests un par un** (voir dans MQTT Explorer et sur le dashboard) :
   - main devant chaque HC-SR04 (< 15 cm) : LED rouge, `parking/placeN/etat` = occupee ;
   - souffler sur le DHT22 : `parking/zone1/temperature` change (toutes les 5 s) ;
   - passer devant l'IR : la barriere s'ouvre puis se ferme apres 5 s (si une place est libre) ;
   - bouton « Ventilateur ON » en mode manuel : le relais claque.
   Si le relais est inverse (ON quand il faut OFF), echanger `RELAIS_ON` / `RELAIS_OFF` dans le firmware.

## Etape 2 : TLS sur l'ESP32 (exigence du cahier des charges)

1. Regenerer le certificat du broker avec l'IP du PC : `sh mosquitto/gen-cert-ip.sh <IP>`
   (Git Bash en administrateur), puis redemarrer Mosquitto.
2. Dans `secrets.h` : `MQTT_TLS 1`, `MQTT_PORT 8883`, coller le contenu de `ca.crt` dans `MQTT_CA_CERT`.
3. Televerser et verifier `MQTT... connecte`. Ensuite commenter `listener 1883` dans mosquitto.conf.

Si l'IP du PC change (autre reseau), refaire l'etape 1.
