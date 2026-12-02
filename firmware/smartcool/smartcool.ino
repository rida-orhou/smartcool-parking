// SmartCool Parking : firmware ESP32
// Bibliotheques : PubSubClient, DHT sensor library, ESP32Servo, ArduinoJson
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <ESP32Servo.h>
#include <ArduinoJson.h>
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
const int PIN_IR     = 36;

// Relais : inverser si le module est actif a l'etat bas
const int RELAIS_ON  = HIGH;
const int RELAIS_OFF = LOW;

const float SEUIL_OCCUPE_CM = 15.0;   // distance < 15 cm => place occupee
// Zone 1 = places 1 a 3, un DHT22 et un ventilateur (topics parking/zone1/...)

DHT dht(PIN_DHT, DHT22);
Servo barriere;
#if MQTT_TLS
WiFiClientSecure net;                  // MQTT chiffre (TLS), certificat du broker verifie par la CA
#else
WiFiClient net;                        // MQTT sans TLS (tests uniquement)
#endif
PubSubClient mqtt(net);

bool etat[3] = {false, false, false};  // true = occupee
bool irAvant = false, barriereOuverte = false;
unsigned long tCapt = 0, tTemp = 0, tFermeture = 0;

float mesureDistance(int i) {
  digitalWrite(TRIG[i], LOW);  delayMicroseconds(2);
  digitalWrite(TRIG[i], HIGH); delayMicroseconds(10);
  digitalWrite(TRIG[i], LOW);
  long duree = pulseIn(ECHO[i], HIGH, 30000);
  if (duree == 0) return 999;
  return duree * 0.0343 / 2;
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

void ouvrirBarriere() {
  barriere.write(90);
  barriereOuverte = true;
  tFermeture = millis() + 5000;
  mqtt.publish("parking/barriere/etat", "ouverte", true);
}
void fermerBarriere() {
  barriere.write(0);
  barriereOuverte = false;
  mqtt.publish("parking/barriere/etat", "fermee", true);
}

void callback(char* topic, byte* payload, unsigned int len) {
  String msg;
  for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];
  msg.trim();
  String t = String(topic);
  if (t == "parking/barriere/commande") {
    if (msg == "ouvrir") ouvrirBarriere();
    else if (msg == "fermer") fermerBarriere();
  } else if (t == "parking/zone1/ventilation") {
    bool on = (msg == "on");
    digitalWrite(PIN_RELAIS, on ? RELAIS_ON : RELAIS_OFF);
    mqtt.publish("parking/zone1/ventilation/etat", on ? "on" : "off", true);
  }
}

void connecterWifi() {
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi OK : " + WiFi.localIP().toString());
}
void connecterMqtt() {
  while (!mqtt.connected()) {
    Serial.print("MQTT... ");
    if (mqtt.connect("esp32-parking", MQTT_USER, MQTT_PASS)) {
      Serial.println("connecte");
      mqtt.subscribe("parking/barriere/commande");
      mqtt.subscribe("parking/zone1/ventilation");
      for (int i = 0; i < 3; i++) publierEtat(i);
    } else {
      Serial.print("echec, code=");
      Serial.println(mqtt.state());
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 3; i++) {
    pinMode(TRIG[i], OUTPUT);  pinMode(ECHO[i], INPUT);
    pinMode(LED_R[i], OUTPUT); pinMode(LED_V[i], OUTPUT);
  }
  pinMode(PIN_RELAIS, OUTPUT);
  digitalWrite(PIN_RELAIS, RELAIS_OFF);
  pinMode(PIN_IR, INPUT);
  dht.begin();
  barriere.attach(PIN_SERVO);
  barriere.write(0);

  connecterWifi();
#if MQTT_TLS
  // Heure par NTP : necessaire pour verifier la date de validite du certificat
  configTime(0, 0, "pool.ntp.org", "time.google.com");
  Serial.print("Heure NTP");
  for (int i = 0; i < 20 && time(nullptr) < 1700000000; i++) { delay(500); Serial.print("."); }
  Serial.println(time(nullptr) > 1700000000 ? " OK" : " echec (pas d'Internet ?)");
  net.setCACert(MQTT_CA_CERT);
#endif
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(callback);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connecterWifi();
  if (!mqtt.connected()) connecterMqtt();
  mqtt.loop();
  unsigned long now = millis();

  if (now - tCapt > 500) {
    tCapt = now;
    for (int i = 0; i < 3; i++) {
      bool occ = mesureDistance(i) < SEUIL_OCCUPE_CM;
      if (occ != etat[i]) { etat[i] = occ; publierEtat(i); }
      digitalWrite(LED_R[i], etat[i]);
      digitalWrite(LED_V[i], !etat[i]);
    }
    bool ir = (digitalRead(PIN_IR) == LOW);
    if (ir && !irAvant) mqtt.publish("parking/entree/detection", "1");
    irAvant = ir;
  }

  if (now - tTemp > 5000) {
    tTemp = now;
    float t = dht.readTemperature(), h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      StaticJsonDocument<96> doc;
      doc["temperature"] = t; doc["humidite"] = h;
      char buf[96]; serializeJson(doc, buf);
      mqtt.publish("parking/zone1/temperature", buf);
    }
  }

  if (barriereOuverte && now > tFermeture) fermerBarriere();
}
