# SmartCool Parking : parking intelligent avec regulation thermique (IoT)

Projet de fin de module IoT, Faculte des Sciences Semlalia (Universite Cadi Ayyad, Marrakech),
Licence SI (SINFO) 3eme annee, A.U. 2026/2027.

Depot : https://github.com/rida-orhou/smartcool-parking

**Equipe** : Rida ORHOU (chef de projet, application), Mohamed Adam EZERRAH (perception),
Abdelmajid OUAMI (passerelle / reseau), Marouane YAHIA (traitement).

## Principe
Trois capteurs ultrason detectent l'occupation des places, un DHT22 mesure la temperature et l'humidite
de la zone. Un ESP32 publie les mesures en MQTT. Node-RED applique les regles de decision (barriere,
ventilation avec hysteresis), enregistre l'historique dans MySQL et alimente un tableau de bord protege
par login. La ventilation ne demarre que s'il fait chaud **et** que la zone est occupee : on economise
l'energie quand le parking est vide.

![Tableau de bord Supervision](docs/captures/dashboard-supervision.png)

## Architecture (4 couches)

```mermaid
flowchart LR
  subgraph P[Perception]
    US[3 x HC-SR04] --- DHT[DHT22]
    IR[Capteur IR] --- ACT[Servo SG90, relais + ventilateur, LED]
  end
  subgraph G[Passerelle / reseau]
    ESP[ESP32 Wi-Fi] -->|MQTT 1883 ou TLS 8883| MQ[Broker Mosquitto]
  end
  subgraph T[Traitement]
    NR[Node-RED : regles R1-R6, prevision] --> DB[(MySQL)]
  end
  subgraph A[Application]
    UI[Dashboard Node-RED avec login]
  end
  P --- ESP
  MQ -->|TLS 8883| NR
  NR --> UI
  UI -->|commandes manuelles| NR
```

| Couche | Contenu |
|---|---|
| Perception | 3 HC-SR04 (un par place), DHT22, capteur IR d'entree, servo SG90 (barriere), relais + ventilateur 5 V, LED rouge/verte par place |
| Passerelle / reseau | ESP32 (Wi-Fi), MQTT, broker Mosquitto avec authentification et TLS |
| Traitement | Node-RED : calcul des places libres, regles R1 a R6, stockage MySQL, prevision de temperature |
| Application | Dashboard Node-RED (FlowFuse Dashboard 2) protege par login |

Cablage detaille : [docs/cablage.md](docs/cablage.md).

## Topics MQTT

La zone 1 regroupe les places 1 a 3 (un DHT22 et un ventilateur). Une zone 2 s'ajoute avec les memes topics (`zone2`).

| Topic | Sens | Contenu |
|---|---|---|
| `parking/placeN/etat` | ESP32 -> Node-RED | `{"place":1,"etat":"occupee"}` (retenu) |
| `parking/zone1/temperature` | ESP32 -> Node-RED | `{"temperature":27.4,"humidite":48}` toutes les 5 s |
| `parking/entree/detection` | ESP32 -> Node-RED | `1` quand un vehicule se presente |
| `parking/barriere/commande` | Node-RED -> ESP32 | `ouvrir` / `fermer` |
| `parking/barriere/etat` | ESP32 -> Node-RED | `ouverte` / `fermee` (retenu) |
| `parking/zone1/ventilation` | Node-RED -> ESP32 | `on` / `off` |
| `parking/zone1/ventilation/etat` | ESP32 -> Node-RED | `on` / `off` (retenu) |

## Regles de decision

| Regle | Condition | Action |
|---|---|---|
| R1 | Vehicule a l'entree et au moins une place libre | Ouvrir la barriere (fermeture automatique apres 5 s) |
| R2 | `places_libres = 0` | La barriere reste fermee, alerte « PARKING COMPLET » |
| R3 | `T > 28 °C` et remplissage >= 60 % (au moins 2 places sur 3) | Ventilation de la zone ON |
| R4 | `T >= 35 °C` | Ventilation ON quelle que soit l'occupation, alerte « temperature critique » |
| R5 | `T < 26 °C` | Ventilation OFF |
| R6 | `26 °C <= T <= 28 °C` | Aucun changement (zone d'hysteresis) |

**Mode manuel** : un interrupteur du dashboard suspend les regles de ventilation ; les boutons commandent alors le ventilateur.

Chaque decision est enregistree dans la table `evenements` et affichee dans l'historique du dashboard.
Les regles sont testees sans materiel par `node node-red/test-regles.js` (15 scenarios).

## Tableau de bord
Etat du parking, places libres, taux de remplissage, etat de la barriere, humidite, courbe de temperature (24 h),
prevision de temperature a +30 min, etat du ventilateur, mode manuel, boutons (barriere, ventilateur),
historique des 10 derniers evenements, notifications « COMPLET » et « temperature critique ».

**Bonus prevision** : toutes les minutes, Node-RED lit les mesures des 2 dernieres heures dans MySQL,
calcule une regression lineaire et extrapole la temperature a +30 min, avec la tendance (hausse, baisse, stable).

## Securite
- **Broker** : connexions anonymes refusees, un compte par client (`esp32`, `nodered`), fichier de mots de passe Mosquitto.
- **TLS** : Node-RED se connecte en TLS 1.3 sur le port 8883 (CA du projet). L'ESP32 passe en TLS en mettant
  `MQTT_TLS 1` dans `secrets.h` (verification du certificat du broker par la CA). Le port 1883 ne sert qu'au premier test.
- **Dashboard** : protege par login (`httpNodeAuth` dans `settings.js`, mot de passe hache en bcrypt).
- **Base de donnees** : compte `nodered` limite a SELECT et INSERT ; requetes parametrees (`?`) contre l'injection SQL.
- **Secrets hors du depot** : `secrets.h`, `flows_cred.json`, `settings.js` sont dans `.gitignore`.

## Installation
1. Installer Node.js, Node-RED (`npm install -g --unsafe-perm node-red`), Mosquitto, MySQL.
2. Dans Node-RED, installer `@flowfuse/node-red-dashboard` et `node-red-node-mysql`.
3. Executer `database/schema.sql` dans MySQL, puis creer l'utilisateur `nodered` (voir la fin du fichier).
4. Mosquitto : creer les comptes `mosquitto_passwd "C:\Program Files\mosquitto\passwd" esp32` (idem `nodered`),
   generer les certificats (CA + serveur), puis lancer `mosquitto/demarrer-mosquitto.bat` (ouvre le pare-feu et
   demarre le broker avec `mosquitto/mosquitto.conf`).
5. Firmware : copier `firmware/smartcool/secrets.example.h` en `secrets.h`, remplir les valeurs, ouvrir
   `smartcool.ino` dans l'IDE Arduino (carte *ESP32 Dev Module*) et televerser.
   Bibliotheques : PubSubClient, DHT sensor library, Adafruit Unified Sensor, ESP32Servo, ArduinoJson.
6. Importer `node-red/flows.json`, deployer, ouvrir `http://localhost:1880/dashboard` (page **Supervision** ; les widgets standards restent sur la page **Détails**).

## Lancement
Demarrer dans l'ordre : MySQL, Mosquitto (`mosquitto/demarrer-mosquitto.bat`), Node-RED (`node-red`), puis l'ESP32.
Sans materiel, on peut simuler l'ESP32 avec MQTT Explorer en publiant sur les topics ci-dessus.

## Structure du depot
```
database/schema.sql          tables temperature, occupation, evenements
firmware/smartcool/          firmware ESP32 (smartcool.ino, secrets.example.h)
mosquitto/                   configuration du broker, script de demarrage, certificat avec IP
node-red/flows.json          flux Node-RED (regles, MySQL, dashboard)
node-red/supervision.vue     source du tableau de bord Supervision (template Vue, copie dans flows.json)
node-red/test-regles.js      tests des regles sans materiel
docs/                        cablage, scenarios de tests, captures d'ecran
```
