// SmartCool Parking : firmware ESP32
// Bibliotheques : PubSubClient, DHT sensor library, ESP32Servo, ArduinoJson, LiquidCrystal I2C
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <ESP32Servo.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include "src/LiquidCrystal_I2C/LiquidCrystal_I2C.h"   // bibliotheque incluse dans le dossier du sketch
#include "secrets.h"

#ifndef MQTT_TLS
#define MQTT_TLS 0                     // 0 = port 1883 sans TLS, 1 = port 8883 avec TLS
#endif
#if MQTT_TLS
#include <WiFiClientSecure.h>
#endif

// ---------- Broches ----------
const int TRIG[3]  = {5, 18, 19};
const int ECHO[3]  = {34, 35, 32};
const int LED_R[3] = {13, 14, 27};
const int LED_V[3] = {26, 25, 33};
const int PIN_SERVO  = 23;
const int PIN_RELAIS = 16;
const int PIN_DHT    = 4;
const int PIN_IR        = 22;          // OUT du capteur IR d'ENTREE (actif a l'etat bas)
const int PIN_IR_SORTIE = 15;          // OUT du capteur IR de SORTIE (actif a l'etat bas)
const int PIN_SDA    = 21;             // ecran LCD 16x2 I2C
const int PIN_SCL    = 17;

// Relais SRD-05VDC (module 5 V, actif a l'etat bas) pilote en drain ouvert :
// ON = broche a LOW, OFF = broche flottante (le module se tire lui-meme a 5 V).
// Un HIGH a 3,3 V ne suffit pas a relacher un module alimente en 5 V.
void relais(bool on) {
  if (on) { pinMode(PIN_RELAIS, OUTPUT); digitalWrite(PIN_RELAIS, LOW); }
  else    { pinMode(PIN_RELAIS, INPUT); }
}

// Barriere : angles du servo SG90 et temporisations
// Montage de la maquette : 90 deg = bras baisse (fermee), 0 deg = bras leve vers le haut (ouverte)
const int ANGLE_FERMEE = 90;
const int ANGLE_OUVERTE = 0;
const unsigned long OUVERTURE_MS     = 5000;   // la barriere reste levee 5 s puis se referme
const unsigned long IR_BLOQUE_MS     = 15000;  // IR actif > 15 s => capteur ignore (mal regle)

// Calibrage au demarrage (parking vide) : chaque capteur memorise sa distance "vide"
// (souvent le mur de la maquette). Occupee si distance < vide - MARGE_CM.
const float MARGE_CM    = 2.0;
const float VIDE_DEFAUT[3] = {9.5, 30.0, 8.0};  // mesures maquette vide (09/12/2026)
const float SEUIL_MAX_CM = 10.0;       // jamais "occupee" au-dela de 10 cm (place sans mur)
const float VIDE_MAX_CM = 30.0;        // pas d'echo / trop loin => 30 cm
const float OCC_MIN_CM  = 1.0;         // en dessous : mesure parasite
// Mode local (sans broker MQTT) : memes regles que Node-RED (R3, R4, R5)
const float SEUIL_VENT_ON   = 27.0;    // ON des que T > 27 (strictement)
const float SEUIL_VENT_OFF  = 26.5;    // OFF si T < 26,5 (hysteresis : evite le clic-clic du relais)
// Zone 1 = places 1 a 3, un DHT22 et un ventilateur (topics parking/zone1/...)

DHT dht(PIN_DHT, DHT11);           // capteur bleu = DHT11 (DHT22 = blanc)
Servo barriere;
LiquidCrystal_I2C* lcd = nullptr;
#if MQTT_TLS
WiFiClientSecure net;                  // MQTT chiffre (TLS), certificat du broker verifie par la CA
#else
WiFiClient net;                        // MQTT sans TLS (tests uniquement)
#endif
PubSubClient mqtt(net);

bool etat[3] = {false, false, false};  // true = occupee
float dist[3] = {999, 999, 999};
float vide[3] = {VIDE_MAX_CM, VIDE_MAX_CM, VIDE_MAX_CM};
uint8_t compteur[3] = {0, 0, 0};       // anti-rebond : 2 lectures identiques avant changement
bool irAvant = false, irBloque = false, barriereOuverte = false, ventOn = false;
unsigned long tIrDebut = 0;
bool irSortieAvant = false, irSortieBloque = false, ouvertePourSortie = false;
unsigned long tIrSortieDebut = 0;
float temperature = NAN, humidite = NAN;
unsigned long tCapt = 0, tTemp = 0, tFermeture = 0, tLcd = 0, tWifi = 0, tMqtt = 0, tDebug = 0;
bool wifiAnnonce = false;

float mesureDistance(int i) {
  digitalWrite(TRIG[i], LOW);  delayMicroseconds(2);
  digitalWrite(TRIG[i], HIGH); delayMicroseconds(10);
  digitalWrite(TRIG[i], LOW);
  long duree = pulseIn(ECHO[i], HIGH, 30000);
  if (duree == 0) return 999;
  return duree * 0.0343 / 2;
}

float mediane3(int i) {
  float a = mesureDistance(i); delay(15);
  float b = mesureDistance(i); delay(15);
  float c = mesureDistance(i);
  if (a > b) { float t = a; a = b; b = t; }
  if (b > c) { float t = b; b = c; c = t; }
  if (a > b) { float t = a; a = b; b = t; }
  return b;
}

float seuil(int i) {
  float s = vide[i] - MARGE_CM;
  return s > SEUIL_MAX_CM ? SEUIL_MAX_CM : s;
}

void calibrer() {
  for (int i = 0; i < 3; i++) {
    float d = mediane3(i);
    if (d > VIDE_MAX_CM) d = VIDE_MAX_CM;
    // Une voiture deja garee au demarrage donnerait une distance plus courte :
    // on garde alors la valeur mesuree sur la maquette vide
    vide[i] = d > VIDE_DEFAUT[i] ? d : VIDE_DEFAUT[i];
    Serial.printf("Calibrage place %d : vide = %.1f cm, occupee si < %.1f cm\n",
                  i + 1, vide[i], seuil(i));
  }
}

int placesLibres() {
  int n = 0;
  for (int i = 0; i < 3; i++) if (!etat[i]) n++;
  return n;
}

void publierEtat(int i) {
  StaticJsonDocument<96> doc;
  doc["place"] = i + 1;
  doc["etat"]  = etat[i] ? "occupee" : "libre";
  char buf[96], topic[32];
  serializeJson(doc, buf);
  snprintf(topic, sizeof(topic), "parking/place%d/etat", i + 1);
  mqtt.publish(topic, buf, true);
}

void ouvrirBarriere(const char* raison) {
  if (barriereOuverte) return;                 // deja levee : on garde la meme echeance
  tFermeture = millis() + OUVERTURE_MS;
  barriere.write(ANGLE_OUVERTE);
  barriereOuverte = true;
  ouvertePourSortie = (strcmp(raison, "sortie") == 0);
  mqtt.publish("parking/barriere/etat", "ouverte", true);
  Serial.printf("Barriere : ouverte (%s)\n", raison);
}
void fermerBarriere() {
  barriere.write(ANGLE_FERMEE);
  barriereOuverte = false;
  mqtt.publish("parking/barriere/etat", "fermee", true);
  Serial.println("Barriere : fermee");
}

void ventilation(bool on) {
  ventOn = on;
  relais(on);
  mqtt.publish("parking/zone1/ventilation/etat", on ? "on" : "off", true);
  Serial.println(on ? "Ventilation : ON" : "Ventilation : OFF");
}

void callback(char* topic, byte* payload, unsigned int len) {
  String msg;
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];
  msg.trim();
  String t = String(topic);
  if (t == "parking/barriere/commande") {
    if (msg == "ouvrir") ouvrirBarriere("commande MQTT");
    else if (msg == "fermer") fermerBarriere();
  } else if (t == "parking/zone1/ventilation") {
    ventilation(msg == "on");
  }
}

// ---------- Ecran LCD ----------
void initLcd() {
  Wire.begin(PIN_SDA, PIN_SCL);
  const uint8_t adresses[] = {0x27, 0x3F};
  for (uint8_t a : adresses) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      lcd = new LiquidCrystal_I2C(a, 16, 2);
      lcd->init();
      lcd->backlight();
      lcd->setCursor(0, 0); lcd->print("SmartCool");
      lcd->setCursor(0, 1); lcd->print("Parking  G30");
      Serial.printf("LCD trouve a l'adresse 0x%02X\n", a);
      return;
    }
  }
  Serial.println("LCD introuvable (verifier SDA=21, SCL=17, VCC=5V, GND)");
}

void afficherLcd() {
  if (!lcd) return;
  char l1[17], l2[17];
  int libres = placesLibres();
  if (barriereOuverte)      snprintf(l1, sizeof(l1), ouvertePourSortie ? "Au revoir !     " : "Bienvenue !     ");
  else if (libres == 0)     snprintf(l1, sizeof(l1), "COMPLET  0/3    ");
  else                      snprintf(l1, sizeof(l1), "Libres : %d/3    ", libres);
  if (isnan(temperature))   snprintf(l2, sizeof(l2), "T:--.-C  V:%-3s  ", ventOn ? "ON" : "OFF");
  else                      snprintf(l2, sizeof(l2), "T:%4.1fC  V:%-3s  ", temperature, ventOn ? "ON" : "OFF");
  lcd->setCursor(0, 0); lcd->print(l1);
  lcd->setCursor(0, 1); lcd->print(l2);
}

// ---------- Reseau (non bloquant : le parking marche aussi sans Wi-Fi) ----------
void gererReseau(unsigned long now) {
  if (WiFi.status() != WL_CONNECTED) {
    wifiAnnonce = false;
    if (now - tWifi > 25000 || tWifi == 0) {
      tWifi = now;
      Serial.printf("WiFi : tentative de connexion a \"%s\" (statut %d)\n", WIFI_SSID, WiFi.status());
      if (tWifi != now || true) {
        int n = WiFi.scanNetworks();
        bool vu = false;
        for (int k = 0; k < n; k++) if (WiFi.SSID(k) == WIFI_SSID) {
          vu = true;
          Serial.printf("  reseau trouve : signal %d dBm, canal %d, securite %d\n",
                        WiFi.RSSI(k), WiFi.channel(k), (int)WiFi.encryptionType(k));
        }
        if (!vu) Serial.printf("  reseau introuvable (%d reseaux visibles)\n", n);
      }
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASS);
    }
    return;
  }
  if (!wifiAnnonce) {
    wifiAnnonce = true;
    Serial.println("WiFi OK : " + WiFi.localIP().toString());
  }
  if (!mqtt.connected()) {
    if (now - tMqtt > 5000 || tMqtt == 0) {
      tMqtt = now;
      Serial.print("MQTT... ");
      if (mqtt.connect("esp32-parking", MQTT_USER, MQTT_PASS)) {
        Serial.println("connecte");
        mqtt.subscribe("parking/barriere/commande");
        mqtt.subscribe("parking/zone1/ventilation");
        for (int i = 0; i < 3; i++) publierEtat(i);
      } else {
        Serial.print("echec, code=");
        Serial.println(mqtt.state());
      }
    }
    return;
  }
  mqtt.loop();
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== SmartCool Parking ===");
  for (int i = 0; i < 3; i++) {
    pinMode(TRIG[i], OUTPUT);  pinMode(ECHO[i], INPUT);
    pinMode(LED_R[i], OUTPUT); pinMode(LED_V[i], OUTPUT);
  }
  relais(false);                         // ventilateur arrete au demarrage
  pinMode(PIN_IR, INPUT_PULLUP);
  pinMode(PIN_IR_SORTIE, INPUT_PULLUP);
  dht.begin();
  barriere.setPeriodHertz(50);
  barriere.attach(PIN_SERVO, 500, 2400);   // plage d'impulsions du SG90
  barriere.write(ANGLE_FERMEE);
  initLcd();
  calibrer();
  // Etat initial des places et de l'IR : pas d'ouverture "fantome" au demarrage
  for (int i = 0; i < 3; i++) {
    etat[i] = mediane3(i) < seuil(i);
    digitalWrite(LED_R[i], etat[i]);
    digitalWrite(LED_V[i], !etat[i]);
  }
  irAvant = (digitalRead(PIN_IR) == LOW);
  tIrDebut = millis();
  irSortieAvant = (digitalRead(PIN_IR_SORTIE) == LOW);
  tIrSortieDebut = millis();

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setMinSecurity(WIFI_AUTH_WPA_PSK);   // accepte WPA/WPA2/WPA3 (point d'acces de telephone)
#if MQTT_TLS
  // Heure par NTP : necessaire pour verifier la date de validite du certificat
  configTime(0, 0, "pool.ntp.org", "time.google.com");
  net.setCACert(MQTT_CA_CERT);
#endif
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(callback);
}

void loop() {
  unsigned long now = millis();
  gererReseau(now);
  bool enLigne = mqtt.connected();

  if (now - tCapt > 500) {
    tCapt = now;
    for (int i = 0; i < 3; i++) {
      dist[i] = mediane3(i);
      bool occ = dist[i] > OCC_MIN_CM && dist[i] < seuil(i);
      if (occ != etat[i]) compteur[i]++; else compteur[i] = 0;
      if (compteur[i] >= 3) {               // 3 lectures de suite (~1,5 s) : plus de clignotement
        compteur[i] = 0;
        etat[i] = occ;
        publierEtat(i);
        Serial.printf("Place %d : %s\n", i + 1, occ ? "occupee" : "libre");
        // La sortie est detectee par le capteur IR de sortie (plus par la place qui se libere)
      }
      digitalWrite(LED_R[i], etat[i]);
      digitalWrite(LED_V[i], !etat[i]);
    }
    bool irBrut = (digitalRead(PIN_IR) == LOW);
    if (irBrut && !irAvant) tIrDebut = now;
    if (!irBrut) irBloque = false;
    if (irBrut && !irBloque && now - tIrDebut > IR_BLOQUE_MS) {
      irBloque = true;
      Serial.println("IR : actif depuis 15 s, capteur ignore (regler son potentiometre)");
    }
    if (irBrut && !irAvant) {
      Serial.println("IR : vehicule a l'entree");
      mqtt.publish("parking/entree/detection", "1");
      // Decision locale, avec ou sans broker : la barriere ne depend pas du reseau
      // (Node-RED peut aussi envoyer "ouvrir", sans effet si elle est deja levee)
      if (placesLibres() > 0) ouvrirBarriere("entree");
      else                    Serial.println("Parking complet : barriere reste fermee");
    }
    irAvant = irBrut;

    // IR de sortie : une voiture qui sort => on leve toujours la barriere (pas de condition de places)
    bool irSortie = (digitalRead(PIN_IR_SORTIE) == LOW);
    if (irSortie && !irSortieAvant) tIrSortieDebut = now;
    if (!irSortie) irSortieBloque = false;
    if (irSortie && !irSortieBloque && now - tIrSortieDebut > IR_BLOQUE_MS) {
      irSortieBloque = true;
      Serial.println("IR sortie : actif depuis 15 s, capteur ignore (regler son potentiometre)");
    }
    if (irSortie && !irSortieAvant) {
      Serial.println("IR : vehicule a la sortie");
      mqtt.publish("parking/sortie/detection", "1");
      ouvrirBarriere("sortie");
    }
    irSortieAvant = irSortie;
  }

  if (now - tTemp > 5000) {
    tTemp = now;
    float t = dht.readTemperature(), h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      temperature = t; humidite = h;
      StaticJsonDocument<96> doc;
      doc["temperature"] = t; doc["humidite"] = h;
      char buf[96]; serializeJson(doc, buf);
      mqtt.publish("parking/zone1/temperature", buf);
      {  // regle locale appliquee avec ou sans broker : T > 27 => ventilateur ON
        if (!ventOn && t > SEUIL_VENT_ON) ventilation(true);
        else if (ventOn && t < SEUIL_VENT_OFF) ventilation(false);
      }
    } else {
      Serial.println("DHT11 : lecture impossible");
    }
  }

  if (now - tDebug > 2000) {
    tDebug = now;
    Serial.printf("[capteurs] d1=%.0f d2=%.0f d3=%.0f cm | IR entree=%d sortie=%d | T=%.1f H=%.0f | %s\n",
                  dist[0], dist[1], dist[2], digitalRead(PIN_IR) == LOW, digitalRead(PIN_IR_SORTIE) == LOW,
                  temperature, humidite, enLigne ? "MQTT" : "hors ligne");
  }

  if (now - tLcd > 500) { tLcd = now; afficherLcd(); }

  if (barriereOuverte && (long)(now - tFermeture) > 0) fermerBarriere();
}
