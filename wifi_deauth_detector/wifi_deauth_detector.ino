// Détecteur passif d'attaques WiFi (désauthentification / désassociation)
//
// L'ESP32 passe en mode "promiscuous" (écoute passive de tous les paquets
// WiFi à proximité, sans s'associer à aucun réseau) et compte les trames
// de gestion de type "deauth" et "disassoc". Une fréquence anormalement
// élevée de ces trames, ciblant ton point d'accès ou tes appareils,
// est un signe classique d'attaque visant à couper les connexions WiFi.
//
// ATTENTION : ce sketch n'envoie AUCUN paquet, il écoute uniquement.
// Utilise-le sur un canal correspondant à celui de ta box (voir
// TARGET_CHANNEL) ou en balayant tous les canaux (CHANNEL_HOP = true).

#include <WiFi.h>
#include <esp_wifi.h>

// --- À adapter ---
// MAC de ta box / point d'accès (format "AA:BB:CC:DD:EE:FF"), trouvable
// dans l'interface d'admin de ta box ou via un scan WiFi classique.
// Laisse vide ("") pour compter toutes les trames deauth/disassoc, peu
// importe la cible.
const char* TARGET_BSSID = "";

const bool CHANNEL_HOP = true;     // balaye les canaux 1 à 13
const int TARGET_CHANNEL = 6;      // utilisé seulement si CHANNEL_HOP = false
const unsigned long HOP_INTERVAL_MS = 500;
const unsigned long REPORT_INTERVAL_MS = 10000;

// Seuil au-delà duquel on considère le trafic comme suspect
// (nombre de trames deauth/disassoc par fenêtre de rapport)
const unsigned long SUSPICION_THRESHOLD = 10;

volatile unsigned long deauthCount = 0;
volatile unsigned long disassocCount = 0;
volatile unsigned long matchingCount = 0; // trames concernant TARGET_BSSID

unsigned long lastHopAt = 0;
unsigned long lastReportAt = 0;
int currentChannel = 1;

uint8_t targetMac[6];
bool hasTarget = false;

bool parseMac(const char* str, uint8_t* out) {
  return sscanf(str, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
                &out[0], &out[1], &out[2], &out[3], &out[4], &out[5]) == 6;
}

// Format générique d'une trame de gestion 802.11
typedef struct {
  uint16_t frame_ctrl;
  uint16_t duration_id;
  uint8_t addr1[6]; // destination
  uint8_t addr2[6]; // source
  uint8_t addr3[6]; // BSSID
} wifi_mgmt_hdr_t;

void IRAM_ATTR snifferCallback(void* buf, wifi_promiscuous_pkt_type_t type) {
  if (type != WIFI_PKT_MGMT) return;

  const wifi_promiscuous_pkt_t* pkt = (wifi_promiscuous_pkt_t*) buf;
  const uint8_t* payload = pkt->payload;
  uint8_t frameType = (payload[0] & 0xF0) >> 4;
  uint8_t frameSubtype = (payload[0] & 0xF0); // garde le masque haut, on regarde le sous-type plus bas

  // Sous-type de trame de gestion : bits 4-7 de l'octet 0
  uint8_t subtype = payload[0] >> 4;
  // Type 0 = trame de gestion ; sous-types : 0xC = deauth, 0xA = disassoc
  if (subtype != 0x0C && subtype != 0x0A) return;

  const wifi_mgmt_hdr_t* hdr = (const wifi_mgmt_hdr_t*) payload;

  bool matchesTarget = false;
  if (hasTarget) {
    if (memcmp(hdr->addr2, targetMac, 6) == 0 || memcmp(hdr->addr1, targetMac, 6) == 0) {
      matchesTarget = true;
    }
  }

  if (subtype == 0x0C) deauthCount++;
  else disassocCount++;
  if (matchesTarget) matchingCount++;
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  hasTarget = (strlen(TARGET_BSSID) > 0) && parseMac(TARGET_BSSID, targetMac);
  if (strlen(TARGET_BSSID) > 0 && !hasTarget) {
    Serial.println("ATTENTION: TARGET_BSSID mal formaté, ignoré.");
  }

  WiFi.mode(WIFI_MODE_NULL);
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_promiscuous_rx_cb(&snifferCallback);

  currentChannel = CHANNEL_HOP ? 1 : TARGET_CHANNEL;
  esp_wifi_set_channel(currentChannel, WIFI_SECOND_CHAN_NONE);

  Serial.println("=== Détecteur passif de deauth/disassoc WiFi ===");
  Serial.println("Écoute en cours (aucun paquet émis)...");
  if (hasTarget) {
    Serial.printf("Cible surveillée : %s\n", TARGET_BSSID);
  } else {
    Serial.println("Aucune cible spécifique : comptage global.");
  }
}

void loop() {
  unsigned long now = millis();

  if (CHANNEL_HOP && now - lastHopAt >= HOP_INTERVAL_MS) {
    lastHopAt = now;
    currentChannel = (currentChannel % 13) + 1;
    esp_wifi_set_channel(currentChannel, WIFI_SECOND_CHAN_NONE);
  }

  if (now - lastReportAt >= REPORT_INTERVAL_MS) {
    lastReportAt = now;

    noInterrupts();
    unsigned long deauth = deauthCount;
    unsigned long disassoc = disassocCount;
    unsigned long matching = matchingCount;
    deauthCount = 0;
    disassocCount = 0;
    matchingCount = 0;
    interrupts();

    unsigned long total = deauth + disassoc;
    Serial.printf("[t=%lus] deauth=%lu, disassoc=%lu (total=%lu)",
                  now / 1000, deauth, disassoc, total);
    if (hasTarget) Serial.printf(", visant la cible=%lu", matching);
    Serial.println();

    if (total >= SUSPICION_THRESHOLD) {
      Serial.println("  -> SUSPECT : volume de trames deauth/disassoc anormalement élevé !");
      Serial.println("     Cela peut indiquer une attaque de désauthentification en cours");
      Serial.println("     (ou un environnement WiFi très dense / interférences).");
    }
  }
}
