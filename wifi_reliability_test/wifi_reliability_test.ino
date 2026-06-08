// Test de fiabilité WiFi pour ESP32
//
// Surveille en continu la connexion WiFi et logue sur le port série :
//  - les déconnexions / reconnexions avec horodatage et durée de la coupure
//  - la force du signal (RSSI)
//  - la latence et la perte de paquets vers une adresse cible (ping ICMP)
//
// Laisse tourner le sketch plusieurs heures et regarde le moniteur série
// (ou récupère les logs) pour évaluer la stabilité de ton WiFi.

#include <WiFi.h>
#include <ESP32Ping.h> // Bibliothèque "ESP32Ping" (marian-craciunescu) - à installer via le Gestionnaire de bibliothèques Arduino

// --- À adapter ---
const char* WIFI_SSID = "TON_SSID";
const char* WIFI_PASSWORD = "TON_MOT_DE_PASSE";
const char* PING_TARGET = "8.8.8.8"; // ex: la box ou un serveur DNS public

const unsigned long PING_INTERVAL_MS = 5000;
const unsigned long RSSI_LOG_INTERVAL_MS = 30000;

unsigned long lastPingAt = 0;
unsigned long lastRssiLogAt = 0;

bool wasConnected = false;
unsigned long disconnectedSince = 0;

unsigned long pingsSent = 0;
unsigned long pingsLost = 0;
unsigned long disconnectCount = 0;

void printUptime() {
  unsigned long s = millis() / 1000;
  Serial.printf("[t=%lus] ", s);
}

void connectWiFi() {
  Serial.printf("Connexion au WiFi \"%s\"...\n", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  connectWiFi();
}

void loop() {
  bool connected = (WiFi.status() == WL_CONNECTED);

  // Détection des transitions connecté <-> déconnecté
  if (connected && !wasConnected) {
    printUptime();
    if (disconnectedSince != 0) {
      unsigned long downtime = (millis() - disconnectedSince) / 1000;
      Serial.printf("RECONNECTÉ (coupure de %lus) - IP: %s, RSSI: %d dBm\n",
                    downtime, WiFi.localIP().toString().c_str(), WiFi.RSSI());
    } else {
      Serial.printf("CONNECTÉ - IP: %s, RSSI: %d dBm\n",
                    WiFi.localIP().toString().c_str(), WiFi.RSSI());
    }
  } else if (!connected && wasConnected) {
    printUptime();
    disconnectCount++;
    disconnectedSince = millis();
    Serial.printf("DÉCONNECTÉ (déconnexion n°%lu)\n", disconnectCount);
    connectWiFi();
  }
  wasConnected = connected;

  if (!connected) {
    delay(500);
    return;
  }

  unsigned long now = millis();

  // Log périodique du RSSI
  if (now - lastRssiLogAt >= RSSI_LOG_INTERVAL_MS) {
    lastRssiLogAt = now;
    printUptime();
    Serial.printf("RSSI: %d dBm | déconnexions: %lu | pings perdus: %lu/%lu\n",
                  WiFi.RSSI(), disconnectCount, pingsLost, pingsSent);
  }

  // Ping périodique
  if (now - lastPingAt >= PING_INTERVAL_MS) {
    lastPingAt = now;
    pingsSent++;
    bool ok = Ping.ping(PING_TARGET, 1);
    if (ok) {
      printUptime();
      Serial.printf("PING vers %s : %dms\n", PING_TARGET, Ping.averageTime());
    } else {
      pingsLost++;
      printUptime();
      Serial.printf("PING vers %s : ÉCHEC (perte %lu/%lu)\n",
                    PING_TARGET, pingsLost, pingsSent);
    }
  }
}
