# Rapport : SmartCool Parking
### Parking intelligent avec regulation thermique par zone

Faculte des Sciences Semlalia, Universite Cadi Ayyad, Marrakech
Licence SI (SINFO), 3eme annee · Projet de fin de module IoT · A.U. 2026/2027

Realise par : Rida ORHOU (chef de projet), Mohamed Adam EZERRAH, Abdelmajid OUAMI, Marouane YAHIA

> Brouillon. Les passages marques **[A COMPLETER]** dependent des tests avec le materiel.

---

## 1. Introduction et problematique
Les parkings couverts accumulent de la chaleur (moteurs, eclairage, aeration naturelle insuffisante).
Cette chaleur degrade l'electronique proche (bornes de recharge, armoires techniques) et gene les usagers.
Pourtant la ventilation tourne souvent a plein regime, meme quand le parking est presque vide, ce qui gaspille
de l'energie. Enfin, les conducteurs perdent du temps a chercher une place.

**Objectif** : concevoir un systeme IoT qui detecte en temps reel les places libres ou occupees, pilote une
barriere d'entree, mesure la temperature de chaque zone et ne declenche la ventilation que la ou il y a des
vehicules et une hausse anormale de temperature.

## 2. Cahier des charges (rappel)
- Detection de l'occupation de chaque place, LED verte (libre) ou rouge (occupee).
- Barriere automatique : ouverte s'il reste une place, fermee si le parking est complet.
- Mesure de la temperature et de l'humidite par zone ; ventilation si T > 28 °C et occupation > seuil.
- Tableau de bord temps reel : places libres, taux de remplissage, barriere, courbes, ventilateur, historique, alerte COMPLET.
- Commandes manuelles depuis le tableau de bord.
- Securite : authentification MQTT, TLS, tableau de bord protege par login.

## 3. Architecture du systeme
Le systeme suit l'architecture IoT a 4 couches.

| Couche | Elements | Role |
|---|---|---|
| Perception | 3 HC-SR04, DHT22, capteur IR, servo SG90, relais + ventilateur, 6 LED | Mesurer et agir |
| Passerelle / reseau | ESP32, Wi-Fi, MQTT, broker Mosquitto | Transporter les mesures et les commandes |
| Traitement | Node-RED, MySQL | Decider (regles R1 a R6), stocker, prevoir |
| Application | Dashboard Node-RED | Superviser et commander |

**Choix de MQTT** : protocole publication/abonnement tres leger (en-tete de 2 octets), adapte a un
microcontroleur et au temps reel. Les messages d'etat (places, barriere, ventilateur) sont publies en mode
*retained* : un client qui se connecte recoit immediatement le dernier etat connu.

**Choix du broker** : le cahier des charges citait HiveMQ Cloud. Nous avons retenu Mosquitto installe en local :
pas de dependance a Internet pendant la demo, maitrise complete de la configuration (comptes, certificats, ports),
et les memes mecanismes de securite (authentification + TLS). Le passage a HiveMQ Cloud ne demanderait que de
changer l'adresse, le port et le certificat dans `secrets.h` et dans le noeud broker de Node-RED.

**Mode hybride** : le logiciel (broker, Node-RED, base, dashboard) a ete developpe et valide en simulant l'ESP32
avec MQTT Explorer, puis connecte au materiel reel.

*Inserer : schema d'architecture (README), `captures/flux-node-red.png`.*

## 4. Couche perception (materiel)
Voir `docs/cablage.md` pour le tableau complet des broches.

- **HC-SR04** : un capteur par place ; une distance < 15 cm signifie « occupee ». La broche ECHO (5 V) passe par un
  diviseur 1 kΩ / 2 kΩ pour ne pas depasser 3,3 V sur l'ESP32.
- **DHT22** : temperature et humidite de la zone, lues toutes les 5 s.
- **Capteur IR** : detecte un vehicule a l'entree.
- **Servo SG90** : barriere (0° fermee, 90° ouverte, fermeture automatique apres 5 s).
- **Relais + ventilateur 5 V** : ventilation de la zone.
- **LED** : rouge (occupee) / verte (libre) pour chaque place, avec resistances de 220 Ω.

*Inserer : photo de la maquette et schema de cablage.* **[A COMPLETER]**

## 5. Couche passerelle : firmware ESP32
Le firmware (`firmware/smartcool/smartcool.ino`, C++ Arduino) :
1. se connecte au Wi-Fi puis au broker avec son compte `esp32` (reconnexion automatique) ;
2. toutes les 500 ms, mesure les 3 distances, met a jour les LED et ne publie l'etat d'une place **que s'il change**
   (economie de messages) ;
3. publie `parking/entree/detection` sur front montant du capteur IR ;
4. toutes les 5 s, publie temperature et humidite en JSON sur `parking/zone1/temperature` ;
5. s'abonne a `parking/barriere/commande` et `parking/zone1/ventilation` et execute les commandes recues.

Les identifiants sont isoles dans `secrets.h`, exclu du depot Git. Le firmware n'utilise pas `delay()` dans la
boucle principale (temporisation par `millis()`), pour rester reactif aux commandes MQTT.

| Topic | Sens | Contenu |
|---|---|---|
| `parking/placeN/etat` | ESP32 -> Node-RED | `{"place":1,"etat":"occupee"}` |
| `parking/zone1/temperature` | ESP32 -> Node-RED | `{"temperature":27.4,"humidite":48}` |
| `parking/entree/detection` | ESP32 -> Node-RED | `1` |
| `parking/barriere/commande` | Node-RED -> ESP32 | `ouvrir` / `fermer` |
| `parking/barriere/etat` | ESP32 -> Node-RED | `ouverte` / `fermee` |
| `parking/zone1/ventilation` | Node-RED -> ESP32 | `on` / `off` |

## 6. Couche traitement : Node-RED et MySQL
Le flux Node-RED s'abonne a `parking/#` et distribue chaque message vers :
- l'enregistrement en base (`occupation`, `temperature`) avec des requetes parametrees ;
- la fonction **Regles**, qui garde l'etat du parking en memoire (contexte de flux) et decide.

### Regles de decision
| Regle | Condition | Action |
|---|---|---|
| R1 | Vehicule a l'entree et au moins une place libre | Ouvrir la barriere |
| R2 | Places libres = 0 | Barriere fermee, alerte COMPLET |
| R3 | T > 28 °C et remplissage >= 60 % | Ventilation ON |
| R4 | T >= 35 °C | Ventilation ON quelle que soit l'occupation, alerte critique |
| R5 | T < 26 °C | Ventilation OFF |
| R6 | Mode manuel | Regles de ventilation suspendues |

**Hysteresis** : la ventilation s'allume au-dessus de 28 °C mais ne s'eteint qu'en dessous de 26 °C. Sans cette
marge, une temperature qui oscille autour de 28 °C ferait claquer le relais en permanence.

### Base de donnees
| Table | Contenu |
|---|---|
| `temperature` | valeur, humidite, horodatage |
| `occupation` | place, etat, horodatage (un enregistrement par changement) |
| `evenements` | type (barriere, ventilateur, alerte), detail, horodatage |

### Bonus : prevision de temperature
Toutes les minutes, Node-RED lit les mesures des 2 dernieres heures et calcule une regression lineaire
(moindres carres) : `T(t) = a·t + b`. La droite est extrapolee a +30 min et la pente donne la tendance
(hausse si > 0,01 °C/min, baisse si < -0,01 °C/min, sinon stable). Cela permet d'anticiper une surchauffe.

## 7. Couche application : tableau de bord
Le dashboard (FlowFuse Dashboard 2) affiche : etat du parking, places libres et taux de remplissage (jauges),
etat de la barriere, humidite, courbe de temperature sur 24 h, prevision a +30 min, etat du ventilateur,
historique des 10 derniers evenements, et des notifications « PARKING COMPLET » et « temperature critique ».
Il permet d'ouvrir la barriere, de passer en mode manuel et de commander le ventilateur.

*Inserer : `captures/dashboard-1.png`, `captures/dashboard-2.png`.*

## 8. Securite
| Menace | Mesure |
|---|---|
| Client MQTT non autorise | `allow_anonymous false`, un compte par client (fichier de mots de passe) |
| Ecoute du reseau | TLS 1.3 sur le port 8883 avec une autorite de certification du projet (Node-RED, ESP32) |
| Acces libre au dashboard | Login HTTP (`httpNodeAuth`), mot de passe hache en bcrypt |
| Injection SQL | Requetes parametrees ; compte MySQL limite a SELECT et INSERT |
| Fuite de mots de passe sur GitHub | `secrets.h`, `flows_cred.json`, `settings.js` dans `.gitignore` |

*Inserer : `captures/mosquitto-tls.png` (negociation TLSv1.3).*

## 9. Tests et resultats
Voir `docs/tests.md`. Les 15 tests automatiques des regles passent. Les scenarios simules (barriere, alerte
COMPLET, ventilation a 31 °C) apparaissent dans l'historique du dashboard.
Tests materiel : **[A COMPLETER apres la seance materiel]**

## 10. Difficultes rencontrees
- Boutons du dashboard qui envoyaient un texte errone (`string on` au lieu de `on`), donc sans effet sur l'ESP32 : corrige.
- Certificat du broker valable seulement pour `localhost` : l'ESP32, qui se connecte par l'IP du PC, le refusait.
  Solution : regenerer le certificat avec l'IP dans le champ *subjectAltName* (`mosquitto/gen-cert-ip.sh`).
- Le reseau Wi-Fi de la faculte n'est pas adapte a l'ESP32 (portail de connexion) : partage de connexion pour la demo.
- **[A COMPLETER : difficultes du montage]**

## 11. Repartition du travail
| Membre | Role | Realisations |
|---|---|---|
| Rida ORHOU | Chef de projet, application | Coordination, dashboard Node-RED, commandes manuelles, alertes, scenarios de tests |
| Mohamed Adam EZERRAH | Perception | Montage, cablage HC-SR04, DHT22, IR, actionneurs, maquette |
| Abdelmajid OUAMI | Passerelle / reseau | Firmware ESP32, broker MQTT, securite TLS |
| Marouane YAHIA | Traitement | Flux Node-RED, regles R1 a R6 avec hysteresis, base MySQL |

## 12. Conclusion et perspectives
SmartCool Parking repond au besoin : l'occupation est connue en temps reel, l'entree est geree automatiquement
et la ventilation ne fonctionne que lorsqu'elle est utile, ce qui reduit la consommation d'energie.
Perspectives : plusieurs zones avec un DHT22 et un ventilateur chacune (topics `parking/zoneN/...` deja prevus),
regulation de la vitesse du ventilateur en PWM, application mobile, prevision du taux de remplissage selon
l'heure et le jour, deploiement sur un broker cloud (HiveMQ).
