// Copier ce fichier en "secrets.h" (meme dossier) et mettre les vraies valeurs.
// secrets.h est ignore par Git : ne jamais le publier.
#define WIFI_SSID  "nom_du_wifi"
#define WIFI_PASS  "mot_de_passe_wifi"
#define MQTT_HOST  "192.168.1.25"     // IP du PC qui execute Mosquitto (ipconfig)
#define MQTT_PORT  1883
#define MQTT_USER  "esp32"
#define MQTT_PASS  "mot_de_passe_mqtt"

// ---- TLS (etape 2, une fois que tout marche en 1883) ----
// Mettre MQTT_TLS a 1, MQTT_PORT a 8883, et coller ci-dessous le contenu de ca.crt
// (C:\Program Files\mosquitto\certs\ca.crt). Le certificat du serveur doit contenir
// l IP du PC : voir mosquitto/gen-cert-ip.sh.
#define MQTT_TLS   0
#define MQTT_CA_CERT R"EOF(
-----BEGIN CERTIFICATE-----
...coller ici le contenu de ca.crt...
-----END CERTIFICATE-----
)EOF"
