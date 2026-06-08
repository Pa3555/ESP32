# Test de fiabilité WiFi (ESP32)

Sketch Arduino pour évaluer si ton WiFi est stable : il détecte les
déconnexions/reconnexions, mesure le RSSI et envoie des pings réguliers
pour repérer la latence et la perte de paquets.

## Installation

1. Dans l'IDE Arduino, installe la bibliothèque **ESP32Ping** (par
   marian-craciunescu) via le Gestionnaire de bibliothèques.
2. Ouvre `wifi_reliability_test.ino`, renseigne `WIFI_SSID`,
   `WIFI_PASSWORD` et éventuellement `PING_TARGET` (par défaut l'IP de
   ta box est un meilleur test que 8.8.8.8 si tu veux isoler le WiFi de
   l'accès Internet).
3. Flashe l'ESP32 et ouvre le moniteur série à 115200 bauds.

## Lecture des résultats

Laisse tourner plusieurs heures (voire une nuit/journée complète). Les
lignes à surveiller :

- `DÉCONNECTÉ` / `RECONNECTÉ (coupure de Xs)` : nombre et durée des
  coupures WiFi.
- `RSSI: X dBm` : force du signal (au-delà de -70 dBm, le signal devient
  faible ; en dessous de -80 dBm, attends-toi à des problèmes).
- `PING ... : Xms` ou `ÉCHEC` : latence et pertes de paquets vers la
  cible choisie.

Un WiFi fiable devrait avoir 0 déconnexion, un RSSI stable et peu/pas de
pings perdus sur une longue période.
