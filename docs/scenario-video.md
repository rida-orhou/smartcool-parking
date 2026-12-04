# Scénario de la vidéo de démonstration (2 min 30)

Vidéo de secours pour la soutenance : on la lance si le montage ne marche pas en séance.

**Avant de filmer**
- Mosquitto et Node-RED lancés, ESP32 alimenté et connecté (Serial Monitor : `MQTT... connecte`).
- Dashboard ouvert dans le navigateur, connecté (`admin`), en plein écran.
- Toutes les places libres, ventilateur éteint, mode automatique.
- Téléphone en mode paysage, posé (ou tenu par un 2e membre). Filmer la maquette et l'écran du PC côte à côte si possible ; sinon alterner les plans.
- Pour chauffer le DHT22 : sèche-cheveux à distance, ou souffler / tenir le capteur dans la main.

| # | Durée | On filme | On fait | On dit (voix off) |
|---|---|---|---|---|
| 1 | 10 s | Maquette entière | Plan large, lent | « SmartCool Parking : trois places, une barrière et un ventilateur, pilotés par un ESP32. » |
| 2 | 10 s | Dashboard | Montrer la connexion (login) puis la page | « Le tableau de bord est protégé par un login. Les 3 places sont libres. » |
| 3 | 25 s | Maquette puis dashboard | Poser une voiture sur la place 1 : LED verte → rouge. Puis place 2 | « Le capteur ultrason détecte la voiture : la LED passe au rouge et le tableau de bord se met à jour. » |
| 4 | 20 s | Entrée | Approcher une voiture du capteur IR : la barrière s'ouvre puis se referme | « Une voiture arrive : il reste une place, la barrière s'ouvre. » |
| 5 | 20 s | Maquette puis dashboard | Poser la 3e voiture → parking complet. Approcher une voiture de l'entrée : la barrière reste fermée | « Le parking est complet : alerte COMPLET, et la barrière reste fermée. » |
| 6 | 30 s | DHT22 puis dashboard | Chauffer le DHT22 au-dessus de 28 °C : courbe qui monte, ventilateur qui démarre | « La température dépasse 28 °C et le parking est occupé : la ventilation démarre automatiquement. » |
| 7 | 15 s | Dashboard puis ventilateur | Arrêter de chauffer : sous 26 °C le ventilateur s'arrête (accélérer la vidéo si c'est long) | « Sous 26 °C, la ventilation s'arrête. Entre 26 et 28 °C rien ne change : c'est l'hystérésis. » |
| 8 | 15 s | Dashboard puis maquette | Mode manuel : bouton « Ventilateur ON », puis « Ouvrir la barrière » | « On peut aussi commander la barrière et le ventilateur à la main depuis le tableau de bord. » |
| 9 | 5 s | Dashboard | Faire défiler jusqu'à l'historique | « Chaque événement est enregistré dans MySQL. » |

**Conseils**
- Filmer chaque plan séparément, puis les coller (CapCut, Clipchamp ou l'éditeur photo de Windows).
- Voix off enregistrée après, au calme, ou sous-titres si la salle est bruyante.
- Garder la vidéo sur le PC **et** sur une clé USB, en .mp4.
