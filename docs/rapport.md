@cover

@toc

# 1. Introduction

## 1.1 Contexte
Dans une ville, trouver une place de parking prend du temps, et dans un parking couvert ou souterrain il fait vite chaud quand il y a beaucoup de voitures. La chaleur vient des moteurs, de l'éclairage et du manque d'aération. Elle gêne les usagers et peut abîmer le matériel électronique qui se trouve près du parking (bornes de recharge, armoires techniques).

L'Internet des Objets (IoT) permet de relier des capteurs et des actionneurs à un réseau pour mesurer, décider et agir automatiquement. Ce projet applique cette idée à un parking.

## 1.2 Problématique
Dans beaucoup de parkings, la ventilation tourne toute la journée, même quand le parking est presque vide. Cela consomme de l'énergie pour rien. De plus, le conducteur ne sait pas à l'avance s'il reste une place.

Notre question est donc la suivante : **comment détecter en temps réel les places libres et n'activer la ventilation que lorsque c'est nécessaire, c'est-à-dire quand il fait chaud et que le parking est bien rempli ?**

## 1.3 Objectifs
Les objectifs du projet sont :

- détecter si chaque place est libre ou occupée et afficher le nombre de places libres ;
- commander une barrière d'entrée qui s'ouvre seulement s'il reste une place ;
- mesurer la température et l'humidité de la zone ;
- activer un ventilateur automatiquement selon la température et le taux de remplissage ;
- enregistrer l'historique et l'afficher sur un tableau de bord avec des commandes manuelles et des alertes ;
- sécuriser les échanges (mots de passe, chiffrement TLS, accès protégé au tableau de bord).

## 1.4 Organisation du rapport
Le rapport suit les quatre couches d'une architecture IoT : perception, réseau, traitement et application. Après le cahier des charges et l'architecture, chaque couche est expliquée, puis viennent les tests, la sécurité, la conclusion, la répartition des tâches et les annexes.

# 2. Étude de l'existant et cahier des charges

## 2.1 Étude de l'existant
Les parkings intelligents existent déjà dans les centres commerciaux et les grandes villes. Ils utilisent des capteurs (ultrasons, magnétiques, caméras) pour compter les places libres et affichent le résultat sur des panneaux à l'entrée. De son côté, la ventilation des parkings souterrains est souvent commandée par un horaire fixe ou par un détecteur de gaz.

Ces deux fonctions (gestion des places et régulation thermique) sont presque toujours séparées. Notre idée est de les relier : l'occupation du parking, qui est la vraie source de chaleur, sert à décider quand ventiler.

## 2.2 Solution proposée
Nous réalisons une maquette de parking à 3 places avec :

- un capteur ultrason par place pour savoir si une voiture est présente ;
- une barrière commandée par un servomoteur et un capteur infrarouge à l'entrée ;
- un capteur de température et d'humidité pour la zone ;
- un ventilateur commandé par un relais ;
- un système logiciel (Node-RED, MQTT, MySQL) qui applique les règles, garde l'historique et alimente un tableau de bord.

## 2.3 Besoins fonctionnels

| Réf. | Besoin |
|---|---|
| F1 | Détecter l'état (libre ou occupée) de chacune des 3 places |
| F2 | Afficher l'état de chaque place par une LED (verte = libre, rouge = occupée) |
| F3 | Calculer le nombre de places libres et le taux de remplissage |
| F4 | Détecter un véhicule à l'entrée et ouvrir la barrière s'il reste une place |
| F5 | Garder la barrière fermée et afficher « COMPLET » si le parking est plein |
| F6 | Mesurer la température et l'humidité de la zone toutes les 5 secondes |
| F7 | Activer la ventilation de la zone si la température dépasse 28 °C et que le remplissage est d'au moins 60 % |
| F8 | Activer la ventilation si la température atteint 35 °C (seuil critique) et lever une alerte |
| F9 | Éteindre la ventilation quand la température repasse sous 26 °C |
| F10 | Enregistrer les mesures et les événements avec la date et l'heure |
| F11 | Afficher un tableau de bord en temps réel avec l'historique |
| F12 | Permettre la commande manuelle de la barrière et du ventilateur depuis le tableau de bord |
| F13 | (Bonus) Prévoir la température à court terme à partir de l'historique |

## 2.4 Besoins non fonctionnels
- **Temps de réponse** : un changement d'état d'une place doit apparaître sur le tableau de bord en moins de 2 secondes.
- **Fiabilité** : l'ESP32 doit se reconnecter tout seul au Wi-Fi et au broker MQTT.
- **Sécurité** : échanges chiffrés (TLS), comptes séparés, accès au tableau de bord protégé.
- **Coût** : composants peu chers et faciles à trouver au Maroc.
- **Évolutivité** : topics MQTT organisés par place et par zone, pour ajouter des places ou des zones sans tout refaire.
- **Maintenabilité** : code commenté, mots de passe séparés du code, dépôt Git avec un fichier README, tests automatiques des règles.

## 2.5 Choix de réalisation
Nous avons choisi une réalisation **hybride** : une maquette en carton avec de petites voitures, complétée par la simulation. Comme le matériel a été livré tard, la partie logicielle a été testée avec des messages MQTT envoyés à la main, et la logique des capteurs et des actionneurs a été testée avec le simulateur Wokwi. La simulation n'est donc pas notre choix final, mais un moyen de valider le travail avant le montage.

# 3. Architecture du système

## 3.1 Les quatre couches

@archi

@fig 1 | Architecture en quatre couches de SmartCool Parking |

| Couche | Éléments | Rôle |
|---|---|---|
| 1. Perception | 3 capteurs HC-SR04, capteur DHT22, capteur IR FC-51, servomoteur SG90, relais + ventilateur, 6 LED | Mesurer et agir sur le monde physique |
| 2. Passerelle / réseau | ESP32 (Wi-Fi), protocole MQTT, broker Mosquitto avec TLS | Collecter les mesures, les envoyer et recevoir les commandes |
| 3. Traitement | Node-RED et base de données MySQL | Appliquer les règles, décider, stocker l'historique, prévoir |
| 4. Application | Tableau de bord Node-RED (Dashboard 2) avec connexion protégée | Afficher les données et laisser l'utilisateur commander |

Les mesures montent des capteurs vers l'application. Les commandes (ouvrir la barrière, allumer le ventilateur) font le chemin inverse jusqu'aux actionneurs.

## 3.2 Justification des choix
- **ESP32** : il a le Wi-Fi intégré et se programme avec l'IDE Arduino. Un Arduino UNO n'a pas de Wi-Fi, il aurait fallu ajouter un module.
- **MQTT** : c'est un protocole léger, basé sur la publication et l'abonnement, très utilisé en IoT. Il convient bien quand plusieurs capteurs envoient de petits messages. HTTP serait plus lourd pour ce genre d'échange.
- **Mosquitto** : un broker MQTT libre et gratuit, qui s'installe sur un PC. Il permet d'utiliser des mots de passe et le chiffrement TLS. Le cahier des charges citait HiveMQ Cloud ; nous avons préféré un broker local pour ne pas dépendre d'Internet pendant la démonstration et pour maîtriser toute la configuration (comptes, certificats, ports). Les mécanismes de sécurité sont les mêmes, et passer à HiveMQ Cloud ne demanderait que de changer l'adresse et le certificat.
- **Node-RED** : un outil visuel qui permet de construire les règles et le tableau de bord rapidement, sans écrire un gros programme.
- **MySQL** : une base de données relationnelle que nous connaissons déjà en cours.
- **DHT22** : plus précis que le DHT11 (environ 0,5 °C d'erreur contre 2 °C).
- **HC-SR04** : un capteur ultrason très courant et peu cher, adapté pour détecter la présence d'une voiture à faible distance.

# 4. Couche perception

## 4.1 Les capteurs

| Capteur | Grandeur mesurée | Utilisation dans le projet |
|---|---|---|
| HC-SR04 (x3) | Distance (ultrason) | Un par place : si la distance est inférieure à 15 cm, la place est occupée |
| DHT22 | Température et humidité | Mesure de l'ambiance de la zone |
| FC-51 | Obstacle (infrarouge) | Détecte la voiture devant la barrière |

Le HC-SR04 envoie une impulsion ultrasonore et mesure le temps de retour de l'écho. La distance en centimètres se calcule par : *distance = durée (en µs) × 0,0343 / 2*.

## 4.2 Les actionneurs

| Actionneur | Rôle |
|---|---|
| Servomoteur SG90 | Fait monter ou descendre la barrière |
| Module relais 5 V et micro-ventilateur 5 V | Le relais allume le ventilateur sans que l'ESP32 fournisse le courant |
| LED rouge et verte (x3 de chaque) | Indiquent l'état de chaque place |

Pour chaque place, la LED rouge s'allume quand la place est occupée et la LED verte quand elle est libre.

## 4.3 Schéma de câblage

@fig 2 | Schéma de câblage de l'ESP32 (broches des capteurs et actionneurs) | fig02-cablage.png

| Composant | Broche du composant | Broche de l'ESP32 | Remarque |
|---|---|---|---|
| HC-SR04 place 1 | TRIG / ECHO | GPIO 5 / GPIO 34 | Alimenté en 5 V, ECHO via diviseur |
| HC-SR04 place 2 | TRIG / ECHO | GPIO 18 / GPIO 35 | Idem |
| HC-SR04 place 3 | TRIG / ECHO | GPIO 19 / GPIO 32 | Idem |
| DHT22 | DATA | GPIO 4 | Alimenté en 3,3 V |
| Capteur IR FC-51 | OUT | GPIO 36 | Sortie à l'état bas quand un obstacle est détecté |
| LED rouges (places 1, 2, 3) | Anode via 220 Ω | GPIO 13, 14, 27 | Cathode à la masse |
| LED vertes (places 1, 2, 3) | Anode via 220 Ω | GPIO 26, 25, 33 | Cathode à la masse |
| Servo SG90 | Signal | GPIO 23 | Alimenté en 5 V |
| Module relais | IN | GPIO 16 | Alimenté en 5 V |

Toutes les masses (GND) sont reliées ensemble.

## 4.4 Le diviseur de tension
La broche ECHO du HC-SR04 sort un signal de 5 V, alors que les entrées de l'ESP32 supportent 3,3 V. Pour ne pas abîmer la carte, nous plaçons un diviseur de tension sur chaque ECHO : une résistance de 1 kΩ entre ECHO et la broche de l'ESP32, et une résistance de 2 kΩ entre cette broche et la masse. La tension obtenue est 5 × 2 / (1 + 2), soit environ 3,3 V.

## 4.5 La maquette

@fig 3 | Plan de la maquette (gauche) et vue 3D du système (droite, illustration réalisée avec Three.js, ce n'est pas une photo) : 3 places avec capteur HC-SR04 et LED rouge/verte, entrée avec capteur IR et barrière, ventilateur et DHT22 | fig03-maquette.png, fig03b-vue3d.png

La maquette est une plaque en carton avec une route et trois places, qui forment la **zone 1** du parking. Un capteur HC-SR04 est fixé au fond de chaque place, face à la voiture, à 5 à 12 cm du nez de la voiture. Deux LED (rouge et verte) indiquent l'état de la place. À l'entrée se trouvent le capteur infrarouge et la barrière commandée par le servomoteur. Le capteur de température et le ventilateur de la zone sont placés sur le bord de la route. L'ESP32, la breadboard et l'alimentation sont cachés sous la plaque.

**Retard de livraison du matériel.** Le matériel commandé a été livré avec du retard, quelques jours avant la remise du rapport. La maquette est terminée (figure 4). Le câblage a d'abord été préparé sur la breadboard (figure 5), puis tous les composants ont été installés sur la maquette (figures 6 et 7) : un capteur HC-SR04 au fond de chaque place, le capteur IR et le servomoteur à l'entrée, le ventilateur et le relais au bord de la zone, l'ESP32 et la breadboard sur le côté. Pour illustrer le fonctionnement prévu, nous avons aussi réalisé une vue 3D animée (figure 3, à droite) ; il s'agit d'une illustration, pas d'une photo. Une vidéo de cette animation se trouve dans le dépôt (`docs/video`). Le reste de la chaîne a été validé en amont : logique des capteurs et des actionneurs sous Wokwi, traitement et tableau de bord avec des messages MQTT simulés, et 15 tests automatiques réussis. Les tests de fonctionnement sur ce montage et les mesures seront présentés lors de la soutenance.

@fig 4 | Maquette réalisée : trois places (P1 à P3), route d'accès et panneau du boîtier de commande | fig04-maquette-photo.png

@fig 5 | Câblage en cours : capteurs HC-SR04 reliés à la breadboard et à l'ESP32 (gauche), puis montage avec le capteur IR, le servomoteur, le relais et le ventilateur (droite) | fig05a-cablage.png, fig05b-montage.png

@fig 6 | Montage installé sur la maquette : vue de dessus (gauche) et vue en perspective avec les capteurs HC-SR04 au fond des places et le ventilateur (droite) | fig06a-montage-dessus.png, fig06b-montage-face.png

@fig 7 | Vue rapprochée du montage : ESP32, breadboard avec les LED, relais, servomoteur de la barrière et capteur IR à l'entrée | fig07-montage-cote.png


## 4.6 Simulation avec Wokwi
Avant d'avoir tout le matériel, nous avons simulé le montage sur Wokwi, un simulateur d'ESP32 en ligne. Il contient les trois capteurs ultrason, les LED, le servomoteur, le relais et un bouton qui joue le rôle du capteur IR. Comme la bibliothèque du DHT22 n'était pas disponible dans notre compte, la température est simulée avec un potentiomètre (de 0 à 50 °C). Les règles de la barrière et du ventilateur sont codées localement dans ce simulateur pour vérifier la logique. Dans le vrai projet, c'est Node-RED qui décide.

@fig 8 | Simulation Wokwi du montage (circuit : ESP32, 3 HC-SR04, LED, servo, relais) et moniteur série | fig04-wokwi.png

# 5. Couche réseau et passerelle

## 5.1 Rôle de l'ESP32
L'ESP32 lit les capteurs, envoie les mesures sur le réseau Wi-Fi et reçoit les commandes. Il joue le rôle de passerelle entre le monde physique et le logiciel. Concrètement, le programme :

1. se connecte au Wi-Fi puis au broker avec son propre compte, et se reconnecte automatiquement si la connexion est perdue ;
2. toutes les 500 ms, mesure les 3 distances, met à jour les LED et ne publie l'état d'une place **que s'il change**, pour limiter le nombre de messages ;
3. publie un message quand un véhicule se présente devant le capteur IR ;
4. toutes les 5 s, publie la température et l'humidité de la zone ;
5. exécute les commandes reçues (barrière, ventilation) et publie le nouvel état.

La boucle principale n'utilise pas `delay()` mais des temporisations basées sur `millis()`, pour rester réactive aux commandes MQTT. Les identifiants (Wi-Fi, broker) sont dans un fichier `secrets.h` séparé du code et exclu du dépôt Git.

## 5.2 Le protocole MQTT
MQTT fonctionne avec un broker (le serveur) et des clients qui publient des messages sur des topics ou qui s'abonnent à ces topics. Dans notre projet :

- l'ESP32 publie l'état des places et la température ;
- Node-RED s'abonne à ces topics, traite les données, puis publie des commandes ;
- l'ESP32 s'abonne aux topics de commande pour les recevoir.

Nous utilisons le broker Mosquitto, installé sur le PC qui exécute Node-RED. Les états (places, barrière, ventilation) sont publiés avec l'option *retain* : un client qui se connecte reçoit tout de suite le dernier état connu.

## 5.3 Les topics et le format des messages
Comme demandé dans le cahier des charges, la température et la ventilation sont organisées **par zone**. La maquette contient une zone (zone 1 = places 1 à 3, un DHT22 et un ventilateur) ; une zone 2 s'ajouterait avec les mêmes topics en remplaçant `zone1` par `zone2`.

| Topic | Sens | Contenu |
|---|---|---|
| `parking/place1/etat` (idem place2, place3) | ESP32 vers Node-RED | `{"place":1,"etat":"occupee"}` ou `"libre"` |
| `parking/zone1/temperature` | ESP32 vers Node-RED | `{"temperature":27.4,"humidite":48}` |
| `parking/entree/detection` | ESP32 vers Node-RED | `1` |
| `parking/barriere/commande` | Node-RED vers ESP32 | `ouvrir` ou `fermer` |
| `parking/barriere/etat` | ESP32 vers Node-RED | `ouverte` ou `fermee` |
| `parking/zone1/ventilation` | Node-RED vers ESP32 | `on` ou `off` |
| `parking/zone1/ventilation/etat` | ESP32 vers Node-RED | `on` ou `off` |

Les données sont envoyées au format JSON, facile à lire et à traiter dans Node-RED.

## 5.4 Sécurité du réseau
Le broker n'accepte pas les connexions anonymes. Chaque client a un nom d'utilisateur et un mot de passe (un compte pour l'ESP32, un compte pour Node-RED). Les échanges passent par le port 8883 avec TLS : la connexion est chiffrée et le client vérifie le certificat du serveur. Le programme de l'ESP32 contient un client sécurisé (`WiFiClientSecure`) activé par l'option `MQTT_TLS` : il charge le certificat de notre autorité de certification et synchronise son horloge par NTP pour pouvoir vérifier la validité du certificat. Les détails sont donnés dans la partie sécurité.

# 6. Couche traitement

## 6.1 Rôle
C'est la couche qui décide. Elle reçoit les mesures, calcule le nombre de places libres et le taux de remplissage, applique les règles, enregistre l'historique dans la base de données et renvoie des commandes aux actionneurs. Elle est réalisée avec Node-RED et MySQL.

## 6.2 Le flux Node-RED

@fig 9 | Flux Node-RED complet (MQTT in, fonction « Règles », SQL, commandes MQTT, tableau de bord) | fig05-flux.png

@fig 10 | Détail de la fonction « Règles » et des nœuds du tableau de bord | fig06-regles.png

Le flux fonctionne en plusieurs étapes :

1. Un nœud MQTT s'abonne aux topics `parking/#` et reçoit tous les messages envoyés par l'ESP32.
2. Deux fonctions préparent les requêtes SQL : l'une pour l'occupation des places, l'autre pour la température. Un nœud MySQL les enregistre. Les requêtes sont paramétrées (`?`), ce qui protège contre l'injection SQL.
3. Une fonction appelée « Règles » garde en mémoire l'état des 3 places, la dernière température et la dernière humidité, calcule les statistiques et applique les règles de décision.
4. Cette fonction a quatre sorties : les statistiques pour le tableau de bord, la commande de la barrière, la commande de la ventilation et un événement à enregistrer en base.
5. Les commandes sont publiées avec un nœud MQTT de sortie sur les topics `parking/barriere/commande` et `parking/zone1/ventilation`.
6. Une fonction « Vers supervision » regroupe les statistiques, l'état de la barrière, la prévision et l'historique pour la page « Supervision » ; une fonction « Dispatch » alimente les widgets de la page « Détails ».
7. Une fonction « État barrière » affiche l'état réel de la barrière renvoyé par l'ESP32.
8. Une chaîne « Prévision » interroge la base toutes les minutes et calcule la température prévue (voir 6.6).

## 6.3 Les règles de décision

| N° | Condition | Action |
|---|---|---|
| R1 | Véhicule détecté à l'entrée et places libres supérieures à 0 | Commande « ouvrir ». La barrière se referme seule après 5 secondes |
| R2 | Places libres égales à 0 | La barrière reste fermée, le tableau de bord affiche « PARKING COMPLET », une notification apparaît et un événement « alerte » est enregistré |
| R3 | Température supérieure à 28 °C et taux de remplissage d'au moins 60 % | Ventilation de la zone ON |
| R4 | Température d'au moins 35 °C (seuil critique) | Ventilation ON et alerte, même si le parking est presque vide |
| R5 | Température inférieure à 26 °C | Ventilation OFF |
| R6 | Température entre 26 et 28 °C | On ne change rien |

Le seuil de 28 °C est celui du cahier des charges. Le seuil de remplissage de 60 % correspond à au moins 2 places occupées sur 3.

La règle R6 est ce qu'on appelle une **hystérésis**. La ventilation s'allume au-dessus de 28 °C et ne s'éteint qu'en dessous de 26 °C. Sans cette zone, une température qui oscille autour de 28 °C ferait s'allumer et s'éteindre le ventilateur sans arrêt. Les seuils (26, 28, 35 °C et 60 %) sont des paramètres qui peuvent être modifiés en haut de la fonction.

Extrait du code de la règle de ventilation (le code complet est en annexe B) :

```
let nouveau = vent;
if (temp >= SEUIL_CRIT || (temp > SEUIL_ON && taux >= TAUX_MIN)) nouveau = true;
else if (temp < SEUIL_OFF) nouveau = false;
if (auto && nouveau !== vent) {
    vent = nouveau;
    cmdVent = { topic: 'parking/zone1/ventilation', payload: vent ? 'on' : 'off' };
}
```

## 6.4 Le mode manuel
Un interrupteur « Mode manuel » du tableau de bord désactive la décision automatique de la ventilation. Dans ce mode, les boutons « Ventilateur ON » et « Ventilateur OFF » envoient directement la commande. En mode automatique, ces boutons sont ignorés. La barrière peut être ouverte à la main à tout moment avec le bouton « Ouvrir la barrière ».

## 6.5 La base de données
Nous utilisons MySQL avec une base nommée `smartcool` qui contient trois tables.

| Table | Colonnes | Contenu |
|---|---|---|
| temperature | id, valeur, humidite, horodatage | Chaque mesure de température et d'humidité |
| occupation | id, place, etat (libre ou occupee), horodatage | Chaque changement d'état d'une place |
| evenements | id, type, detail, horodatage | Les actions du système : ouverture de la barrière, ventilation ON ou OFF, alertes |

La colonne horodatage se remplit toute seule avec la date et l'heure de l'enregistrement. Node-RED utilise un compte MySQL séparé qui a seulement le droit de lire (SELECT) et d'écrire (INSERT) dans cette base, et pas de la modifier ou de la supprimer. Le script de création des tables est en annexe A.

@fig 11 | Tables occupation et temperature dans MySQL Workbench | fig07a-mysql.png, fig07b-mysql.png

@fig 12 | Table evenements (ventilateur, barrière, alertes) enregistrée par Node-RED | fig08-evenements.png

## 6.6 Bonus : prévision de la température
Pour anticiper une surchauffe, Node-RED calcule chaque minute une prévision de la température à 30 minutes :

1. il lit dans la table `temperature` les mesures des deux dernières heures ;
2. il calcule la droite qui passe au plus près de ces points (régression linéaire par la méthode des moindres carrés) : *T(t) = a·t + b*, où *a* est la pente en °C par minute ;
3. il prolonge cette droite 30 minutes après la dernière mesure ;
4. il affiche la valeur prévue et la tendance : « en hausse » si la pente dépasse 0,01 °C/min (0,6 °C par heure), « en baisse » si elle est inférieure à -0,01 °C/min, sinon « stable ».

Il faut au moins 5 mesures pour faire un calcul ; sinon le tableau de bord affiche « pas assez de mesures ». Cette prévision est simple mais suffit pour voir qu'une zone se réchauffe avant que le seuil ne soit atteint.

# 7. Couche application

## 7.1 Le tableau de bord
Le tableau de bord est construit avec Node-RED Dashboard (version 2). La page principale, « Supervision », est un composant que nous avons écrit nous-mêmes (HTML, CSS et Vue.js dans un nœud ui-template, fichier `node-red/supervision.vue`). Elle s'ouvre dans un navigateur, à l'adresse du PC qui exécute Node-RED, et se met à jour en direct à chaque message MQTT. Une deuxième page, « Détails », garde les widgets standard (jauges, courbe, texte).

| Élément | Contenu |
|---|---|
| Bandeau d'alerte | « PARKING COMPLET » quand il n'y a plus de place (R2), alerte rouge quand la température est critique (R4) |
| Places libres | Le nombre de places libres sur 3, avec l'état de chaque place (P1, P2, P3) en vert ou en rouge |
| Taux de remplissage | Un anneau qui se remplit de 0 à 100 % et le nombre de véhicules garés |
| Température | La dernière mesure, l'humidité, le seuil de 28 °C et la prévision à +30 minutes avec sa tendance |
| Ventilateur | ON ou OFF ; l'hélice tourne quand la ventilation est active |
| Barrière | Ouverte ou Fermée, renvoyé par l'ESP32, avec la lisse qui se lève |
| Plan du parking | Les 3 places vues de dessus : voiture et LED rouge si la place est occupée, LED verte sinon |
| Courbe | L'évolution de la température de la zone 1, avec les deux seuils de l'hystérésis (26 °C et 28 °C) |
| Commandes | Interrupteur « Mode manuel », boutons « Ouvrir la barrière », « Ventilateur ON » et « Ventilateur OFF » (actifs seulement en mode manuel) |
| Historique | Les 10 derniers événements, lus dans la base MySQL |

@fig 13 | Page « Supervision » : parking avec une place libre et barrière ouverte (gauche), puis parking complet avec ventilation active au-dessus de 28 °C (droite) | fig09a-dashboard.png, fig09b-complet.png

@fig 14 | Commandes manuelles et historique des événements enregistrés dans MySQL | fig10-commandes-historique.png

## 7.2 Accès protégé
L'accès au tableau de bord demande un nom d'utilisateur et un mot de passe. Cette protection est réalisée avec l'option `httpNodeAuth` du fichier de configuration de Node-RED. Le mot de passe n'est pas écrit en clair : on enregistre seulement son empreinte (hash bcrypt).

@fig 15 | Fenêtre de connexion demandée avant d'accéder au tableau de bord | fig11-login.png

# 8. Tests et résultats

## 8.1 Méthode
Nous avons testé le système en quatre étapes :

1. **Tests automatiques des règles** : un script (`node-red/test-regles.js`) exécute le code des fonctions Node-RED avec des scénarios et vérifie les décisions, sans matériel ni broker.
2. **Chaîne logicielle** (MQTT, Node-RED, MySQL, tableau de bord) avec des messages envoyés à la main depuis l'outil MQTT Explorer à la place de l'ESP32.
3. **Logique des capteurs et des actionneurs** avec le simulateur Wokwi.
4. **Montage réel** avec l'ESP32 et les capteurs, présenté lors de la soutenance.

## 8.2 Tests automatiques des règles
Le script contient 15 scénarios. Les 15 réussissent.

| N° | Scénario | Résultat attendu |
|---|---|---|
| L1 | T = 29 °C, parking vide | Pas de ventilation (R3 exige 60 %) |
| L2 | T = 29 °C, 2 places sur 3 occupées | Ventilation ON (R3) |
| L3 | La température redescend à 27 °C | La ventilation reste ON (R6) |
| L4 | T = 25,5 °C | Ventilation OFF (R5) |
| L5 | Véhicule à l'entrée, 1 place libre | Commande « ouvrir » (R1) |
| L6, L7 | La 3e place devient occupée, puis nouveau message | Une seule notification « PARKING COMPLET » |
| L8 | Humidité reçue | Affichée en % |
| L9 | Véhicule à l'entrée, parking complet | Pas de commande, événement « alerte » (R2) |
| L10 | T = 36 °C | Ventilation ON et alerte critique (R4) |
| L11 à L13 | Mode manuel et boutons | Pas de décision automatique ; les boutons ne marchent qu'en mode manuel |
| L14, L15 | Prévision avec 20 mesures en hausse, puis sans mesure | 27,5 °C « en hausse » ; « pas assez de mesures » |

## 8.3 Scénarios de bout en bout

| N° | Scénario | Résultat attendu | Résultat obtenu |
|---|---|---|---|
| 1 | La place 1 devient occupée (message MQTT) | Places libres = 2, taux = 33 % | Réussi |
| 2 | Les places 1 et 2 sont occupées | Taux = 67 % | Réussi |
| 3 | Température 31 °C avec un taux de 67 % | Commande « on », événement enregistré | Réussi |
| 4 | Température 27 °C après être montée à 31 °C | La ventilation reste allumée (hystérésis) | Réussi (test automatique L3) |
| 5 | Température 25,5 °C | Commande « off » | Réussi (test automatique L4) |
| 6 | Véhicule à l'entrée avec 1 place libre | Commande « ouvrir », événement enregistré | Réussi |
| 7 | Véhicule à l'entrée avec 3 places occupées | Pas de commande, alerte « parking complet » | Réussi |
| 8 | Affichage de l'historique sur le tableau de bord | Les événements apparaissent, sans doublon | Réussi |
| 9 | Mode manuel, boutons du ventilateur | Le ventilateur suit les boutons | Réussi |
| 10 | Connexion MQTT avec TLS sur le port 8883 | Connexion réussie (MQTT Explorer et Node-RED) | Réussi |
| 11 | Connexion au tableau de bord | Fenêtre de connexion affichée, accès avec le bon mot de passe | Réussi (Figure 15) |
| 12 | Connexion MQTT avec un mauvais mot de passe | Connexion refusée | Réussi (Figure 19) |
| 13 | Connexion MQTT sans TLS sur le port 1883 | Connexion refusée | Réussi (Figure 19). Le port 1883 est ouvert seulement pour le premier test du matériel, puis refermé |
| 14 | Simulation Wokwi : places, barrière, ventilateur, parking complet | Voir le comportement attendu en 4.6 | Réussi en simulation (Figure 8) |
| 15 | Montage réel : HC-SR04, DHT22, servo, relais, LED | Chaque composant réagit comme prévu | Montage terminé, test présenté en soutenance |
| 16 | Coupure puis retour du Wi-Fi de l'ESP32 | Reconnexion automatique | Montage terminé, test présenté en soutenance |
| 17 | ESP32 connecté en TLS sur le port 8883 | Connexion acceptée, certificat vérifié | Montage terminé, test présenté en soutenance |

@fig 16 | Tests avec MQTT Explorer : arbre des topics parking/… et publication manuelle d'une mesure à la place de l'ESP32 | fig12a-mqtt-explorer.png, fig12b-mqtt-explorer.png

## 8.4 Mesures
Les mesures sur le montage réel seront faites sur la maquette : distance mesurée par les HC-SR04 quand une voiture est à 5, 8 et 12 cm, choix définitif du seuil (15 cm provisoire), et temps de réponse entre le changement d'une place et l'affichage sur le tableau de bord.

Le matériel ayant été livré peu avant la remise du rapport, le montage vient d'être terminé : ces mesures seront réalisées et présentées lors de la soutenance.

## 8.5 Limites
- Une partie des tests a été faite avec des messages simulés et non avec les vrais capteurs.
- Le broker, Node-RED et la base de données tournent sur un seul PC. Si ce PC s'arrête, tout s'arrête.
- Les seuils de température (26, 28, 35 °C) et de remplissage (60 %) sont choisis à la main. Pour un vrai parking, il faudrait les ajuster avec des mesures.
- Le HC-SR04 mesure dans un cône d'environ 15 degrés : il faut bien le placer face à la voiture.
- L'état des places est gardé en mémoire dans Node-RED. Après un redémarrage, l'ESP32 renvoie l'état de chaque place (messages *retain*).
- La maquette ne produit pas vraiment de chaleur : pour tester le ventilateur, il faut chauffer le capteur avec un sèche-cheveux ou simuler la température.
- La prévision est une simple droite : elle ne tient pas compte des cycles de la journée.

# 9. Sécurité

## 9.1 Menaces identifiées
Un système IoT envoie des données sur un réseau et peut commander des objets physiques (ici une barrière et un ventilateur). Si quelqu'un prend le contrôle, il peut ouvrir la barrière sans autorisation ou fausser les mesures. Voici les menaces que nous avons identifiées et les mesures prises.

| Menace | Risque | Mesure prise |
|---|---|---|
| Écoute des messages sur le réseau | Lecture des données et vol des mots de passe | Chiffrement TLS sur le port 8883 entre l'ESP32, Node-RED et le broker |
| Connexion non autorisée au broker | Un intrus envoie de fausses mesures ou des commandes | Pas de connexion anonyme, nom d'utilisateur et mot de passe obligatoires |
| Un seul compte pour tout le monde | Si un compte est volé, tout est compromis | Comptes séparés pour l'ESP32 et pour Node-RED |
| Faux broker | L'ESP32 envoie ses données à un intrus | L'ESP32 et Node-RED vérifient le certificat du broker avec notre CA |
| Accès non autorisé au tableau de bord | Commandes manuelles par un inconnu | Fenêtre de connexion avec mot de passe protégé par hash bcrypt |
| Accès trop large à la base de données | Suppression ou modification des données | Compte MySQL limité à SELECT et INSERT sur la base du projet |
| Injection SQL | Exécution de requêtes malveillantes | Requêtes paramétrées dans Node-RED |
| Fuite des mots de passe | Compromission du système | Fichiers de secrets (`secrets.h`, `settings.js`, `flows_cred.json`, clés privées) exclus du dépôt Git grâce au fichier `.gitignore` |
| Capteur en panne ou valeur absurde | Mauvaise décision du système | Contrôle des valeurs (une température doit être un nombre), valeurs inconnues ignorées |
| Perte de connexion | Système aveugle | Reconnexion automatique de l'ESP32 et conservation de l'état grâce à l'option *retain* |

## 9.2 Le chiffrement TLS
Pour chiffrer les échanges, nous avons créé avec OpenSSL notre propre autorité de certification (une CA appelée SmartCool-CA) et un certificat pour le serveur Mosquitto. Le broker écoute sur le port 8883 avec ce certificat. Les clients (Node-RED, MQTT Explorer, ESP32) utilisent le certificat de la CA pour vérifier le serveur.

Le certificat du serveur était d'abord valable seulement pour `localhost` et `127.0.0.1`. Or l'ESP32 se connecte avec l'adresse IP du PC : il refuserait ce certificat. Un script (`mosquitto/gen-cert-ip.sh`) régénère donc le certificat du serveur en ajoutant l'adresse IP du PC dans le champ *subjectAltName*.

La clé privée de la CA et celle du serveur restent sur le PC du broker. Seul le certificat public de la CA est copié chez les clients.

@fig 17 | Connexion MQTT chiffrée (TLS, port 8883) et données reçues | fig13a-tls.png, fig13b-tls.png

@fig 18 | Le broker écoute sur le port 8883 (netstat) | fig14-netstat.png

@fig 19 | Tests négatifs : « Connection refused: Not authorized » avec un mauvais mot de passe (gauche) et « Disconnected from server » sur le port 1883 désactivé (droite) | fig15a-refus.png, fig15b-1883.png

## 9.3 Limites de la sécurité
- Le certificat est auto-signé : il convient pour un projet, mais un système réel utiliserait une vraie autorité de certification.
- Si l'adresse IP du PC change (autre réseau), il faut régénérer le certificat du serveur.
- Les droits par topic (liste de contrôle d'accès) ne sont pas encore configurés : tout client authentifié peut publier sur tous les topics. C'est une amélioration prévue.
- Le tableau de bord est protégé par une authentification simple. Il n'y a pas de gestion de rôles (administrateur et simple utilisateur).

# 10. Conclusion et perspectives

## 10.1 Conclusion
Nous avons réalisé un système IoT complet, de la mesure à l'action, pour un parking intelligent avec régulation thermique. Les quatre couches sont en place : des capteurs et des actionneurs (perception), un ESP32 qui communique en MQTT avec TLS (réseau), Node-RED et MySQL qui appliquent les règles, gardent l'historique et prévoient la température (traitement), et un tableau de bord protégé qui affiche les données et permet de commander le système (application). La ventilation ne fonctionne que lorsqu'elle est utile, ce qui répond au problème de départ : économiser l'énergie quand le parking est vide.

Ce projet nous a appris à relier plusieurs outils (Arduino, MQTT, Node-RED, MySQL), à organiser un travail d'équipe, à tester par étapes avant d'avoir le matériel et à prendre en compte la sécurité dès la conception. Une difficulté a été de ne pas pouvoir tout tester avec le matériel réel dès le début : la simulation, les messages MQTT envoyés à la main et les tests automatiques nous ont permis d'avancer.

## 10.2 Perspectives
- **Prédiction avancée** : prévoir aussi le taux de remplissage selon l'heure et le jour, et démarrer la ventilation à l'avance.
- **Plusieurs zones** : un capteur de température et un ventilateur par zone du parking (les topics `parking/zoneN/...` sont déjà prévus).
- **Notification** : envoyer un message Telegram quand le parking est complet ou quand la température est critique.
- **Sécurité avancée** : listes de contrôle d'accès par topic, rôles sur le tableau de bord.
- **Qualité de l'air** : ajouter un capteur de gaz (par exemple MQ-135) pour détecter les gaz d'échappement.
- **Autres usages** : adapter l'idée à une salle de serveurs ou à une salle de classe.

# 11. Répartition des tâches

| Membre | Rôle | Contribution |
|---|---|---|
| Rida ORHOU | Chef de projet, application | Coordination, cahier des charges, flux Node-RED et tableau de bord, tests, rapport |
| Mohamed Adam EZERRAH | Perception | Montage de la maquette, câblage des capteurs et des actionneurs, tests du matériel |
| Abdelmajid OUAMI | Réseau | Programme de l'ESP32, configuration du broker MQTT, sécurité TLS |
| Marouane YAHIA | Traitement | Règles de décision, base de données MySQL |


# 12. Références et annexes

## 12.1 Dépôt du code
Le code source complet (programme de l'ESP32, flux Node-RED, script SQL, configuration de Mosquitto, tests, README) est disponible ici :

**https://github.com/rida-orhou/smartcool-parking**

## 12.2 Références
- Documentation de Mosquitto : https://mosquitto.org
- Documentation de Node-RED : https://nodered.org
- Documentation de Node-RED Dashboard 2 : https://dashboard.flowfuse.com
- Documentation du noyau Arduino pour ESP32 : https://docs.espressif.com/projects/arduino-esp32
- Simulateur Wokwi : https://wokwi.com
- Documentation du protocole MQTT : https://mqtt.org
- Fiches techniques (datasheets) du HC-SR04, du DHT22, du servomoteur SG90 et du capteur FC-51
- Cours d'Internet des Objets, Faculté des Sciences Semlalia, 2026/2027

## Annexe A : script de la base de données

@file ../database/schema.sql

## Annexe B : fonction « Règles » de Node-RED

@rules

## Annexe C : extraits du programme de l'ESP32

@firmware

Le programme complet se trouve dans le dépôt, dans le dossier `firmware`.

## Annexe D : configuration de Mosquitto (sans mots de passe)

@file ../mosquitto/mosquitto.conf

Commandes OpenSSL utilisées pour créer les certificats :

```
openssl req -x509 -new -nodes -newkey rsa:2048 -keyout ca.key -out ca.crt -days 825 -subj "/CN=SmartCool-CA"
openssl genrsa -out server.key 2048
openssl req -new -key server.key -out server.csr -subj "/CN=localhost"
openssl x509 -req -in server.csr -CA ca.crt -CAkey ca.key -CAcreateserial -out server.crt -days 825 -extfile server.ext
```

Le fichier `server.ext` contient `subjectAltName=DNS:localhost,IP:127.0.0.1,IP:<adresse IP du PC>`.
