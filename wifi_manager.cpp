#include "wifi_manager.h"
#include "config.h"
#include "secrets.h"
#include <WiFi.h>

static unsigned long tCoba = 0;
static bool terhubungSebelumnya = false;

void wifiMulai() {
  WiFi.persistent(false);       // jangan tulis ke flash tiap begin() (menghemat umur flash)
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  tCoba = millis();
}

bool wifiTerhubung() {
  return WiFi.status() == WL_CONNECTED;
}

void wifiPantau() {
  bool konek = wifiTerhubung();

  if (konek != terhubungSebelumnya) {
    terhubungSebelumnya = konek;
    if (konek) {
      LOG("WiFi terhubung. IP: %s, sinyal: %d dBm\n",
          WiFi.localIP().toString().c_str(), (int)WiFi.RSSI());
    } else {
      LOG("WiFi terputus\n");
    }
  }

  // Auto-reconnect bawaan kadang macet; paksa ulang jika terlalu lama putus
  if (!konek && millis() - tCoba >= WIFI_COBA_ULANG_MS) {
    tCoba = millis();
    LOG("WiFi: menyambung ulang...\n");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}

bool wifiTunggu(unsigned long ms) {
  unsigned long mulai = millis();
  while (!wifiTerhubung()) {
    if (millis() - mulai >= ms) return false;
    wifiPantau();
    vTaskDelay(pdMS_TO_TICKS(250));
  }
  return true;
}
