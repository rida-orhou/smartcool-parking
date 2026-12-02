# Scenarios de tests

Legende : ✅ reussi · ⏳ a faire avec le materiel · ❌ echec

## 1. Tests logiciels automatiques (sans materiel)

Commande : `node node-red/test-regles.js` (execute le code des fonctions Node-RED du fichier `flows.json`).

| # | Scenario | Attendu | Resultat |
|---|---|---|---|
| L1 | T = 29 °C, parking vide | Pas de ventilation (R3 exige >= 60 %) | ✅ |
| L2 | T = 29 °C, 2 places sur 3 occupees | Ventilation ON (R3) | ✅ |
| L3 | T redescend a 27 °C | Ventilation reste ON (R6, hysteresis) | ✅ |
| L4 | T = 25,5 °C | Ventilation OFF (R5) | ✅ |
| L5 | Vehicule a l'entree, 1 place libre | Barriere ouverte (R1) | ✅ |
| L6 | 3e place occupee | Notification « PARKING COMPLET » | ✅ |
| L7 | Nouveau message, toujours complet | Pas de 2e notification | ✅ |
| L8 | Humidite recue | Affichee en % | ✅ |
| L9 | Vehicule a l'entree, parking complet | Barriere fermee + evenement « alerte » (R2) | ✅ |
| L10 | T = 36 °C, 2 places occupees | Ventilation ON + alerte critique (R4) | ✅ |
| L11 | Mode manuel, T = 20 °C | Aucune commande automatique (mode manuel) | ✅ |
| L12 | Mode manuel, bouton OFF | Commande `off` sur `parking/zone1/ventilation` | ✅ |
| L13 | Mode auto, bouton ON | Bouton ignore | ✅ |
| L14 | 20 mesures en hausse de 0,02 °C/min | Prevision 27,5 °C « en hausse » | ✅ |
| L15 | Moins de 5 mesures | « pas assez de mesures » | ✅ |

## 2. Tests d'integration simules (MQTT Explorer a la place de l'ESP32)

| # | Message publie | Attendu | Resultat |
|---|---|---|---|
| S1 | Connexion de Node-RED au broker | TLS 1.3 sur 8883, authentifie | ✅ (`captures/mosquitto-tls.png`) |
| S2 | Client sans mot de passe | Connexion refusee | ⏳ |
| S3 | `parking/zone1/temperature` = `{"temperature":31,"humidite":50}` | Ligne dans `temperature`, point sur la courbe, humidite 50 % | ⏳ |
| S4 | `parking/placeN/etat` occupee pour N = 1, 2, 3 | Jauges mises a jour, notification COMPLET | ⏳ |
| S5 | `parking/entree/detection` = `1` avec places libres | `ouvrir` publie sur `parking/barriere/commande` | ✅ (historique du 18/11) |
| S6 | Idem, parking complet | Pas de commande, evenement « alerte » | ✅ (historique du 18/11) |
| S7 | T = 31 °C et 67 % de remplissage | `on` sur `parking/zone1/ventilation` | ✅ (historique du 18/11) |
| S8 | Ouvrir le dashboard sans login | Demande d'identifiants | ⏳ |

## 3. Tests avec le materiel

| # | Action | Attendu | Resultat |
|---|---|---|---|
| M1 | Mise sous tension | `WiFi OK` puis `MQTT... connecte` sur le moniteur serie | ⏳ |
| M2 | Objet a moins de 15 cm de chaque HC-SR04 | LED rouge, `occupee` publie, jauge mise a jour | ⏳ |
| M3 | Retirer l'objet | LED verte, `libre` publie | ⏳ |
| M4 | Passer devant le capteur IR (place libre) | Barriere a 90°, puis fermeture apres 5 s | ⏳ |
| M5 | Passer devant l'IR, 3 places occupees | Barriere reste fermee, alerte COMPLET | ⏳ |
| M6 | Chauffer le DHT22 (main, seche-cheveux) au-dela de 28 °C, 2 places occupees | Relais ON, ventilateur tourne | ⏳ |
| M7 | Laisser refroidir sous 26 °C | Relais OFF | ⏳ |
| M8 | Bouton « Ouvrir la barriere » du dashboard | Le servo s'ouvre | ⏳ |
| M9 | Mode manuel + boutons ventilateur | Le relais suit les boutons | ⏳ |
| M10 | Couper puis remettre le Wi-Fi | L'ESP32 se reconnecte et republie l'etat des places | ⏳ |
| M11 | ESP32 en TLS (`MQTT_TLS 1`, port 8883) | Connexion OK, rien sur le port 1883 | ⏳ |
