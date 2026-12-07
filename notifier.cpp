#include "notifier.h"
#include "config.h"
#include "telegram_client.h"
#include "wifi_manager.h"
#include "bot.h"
#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>

static QueueHandle_t antrean = nullptr;
static NotifHasilCallback callbackHasil = nullptr;

static String buatPesan(Peristiwa p) {
  switch (p) {
    case Peristiwa::BOOT:
      return String("🔌 Tong sampah menyala dan terhubung.\nSinyal WiFi: ") + String((int)WiFi.RSSI()) +
             " dBm\n\nKetik /start untuk membuka menu.";
    case Peristiwa::PENUH:
      return String("🗑️ PERHATIAN! Tong sampah sudah penuh. Mohon segera dikosongkan.");
    case Peristiwa::KOSONG:
      return String("✅ Tong sampah sudah dikosongkan. Siap dipakai lagi.");
  }
  return String("");
}

static uint8_t maksPercobaan(Peristiwa p) {
  return (p == Peristiwa::PENUH) ? NOTIF_MAKS_PERCOBAAN : 2;
}

// Kirim dengan retry + backoff (jeda dilipat dua tiap gagal, dibatasi maksimum)
static bool kirimDenganRetry(Peristiwa p) {
  const uint8_t maks = maksPercobaan(p);
  unsigned long jeda = NOTIF_RETRY_AWAL_MS;

  for (uint8_t i = 1; i <= maks; i++) {
    if (wifiTunggu(WIFI_TUNGGU_MS)) {
      HasilKirim h = telegramKirimPesan(buatPesan(p));  // pesan dibuat ulang (RSSI terbaru)
      if (h == HasilKirim::OK) {
        LOG("Notifikasi terkirim (percobaan ke-%u)\n", i);
        return true;
      }
      if (h == HasilKirim::GAGAL_PERMANEN) return false;  // percuma diulang
    } else {
      LOG("Notifikasi: WiFi belum tersambung\n");
    }

    if (i < maks) {
      LOG("Notifikasi: coba lagi dalam %lu ms\n", jeda);
      vTaskDelay(pdMS_TO_TICKS(jeda));
      jeda = (jeda * 2 > NOTIF_RETRY_MAKS_MS) ? NOTIF_RETRY_MAKS_MS : jeda * 2;
    }
  }
  LOG("Notifikasi: menyerah setelah %u percobaan\n", maks);
  return false;
}

static void taskNotifier(void*) {
  for (;;) {
    // 1) Kirim semua notifikasi yang menunggu di antrean
    Peristiwa p;
    while (xQueueReceive(antrean, &p, 0) == pdTRUE) {
      bool sukses = kirimDenganRetry(p);
      if (callbackHasil) callbackHasil(p, sukses);
      LOG("Sisa stack task notifier: %u byte\n",
          (unsigned)uxTaskGetStackHighWaterMark(nullptr));
    }

    wifiPantau();

    // 2) Dengarkan perintah/tombol dari Telegram (long polling: menunggu beberapa detik)
    if (wifiTerhubung()) {
      HasilKirim h = botPoll();
      if (h == HasilKirim::GAGAL_SEMENTARA)     vTaskDelay(pdMS_TO_TICKS(5000));
      else if (h == HasilKirim::GAGAL_PERMANEN) vTaskDelay(pdMS_TO_TICKS(30000));
    } else {
      vTaskDelay(pdMS_TO_TICKS(1000));
    }
  }
}

void notifierMulai(NotifHasilCallback callback) {
  callbackHasil = callback;
  antrean = xQueueCreate(NOTIF_ANTREAN_PANJANG, sizeof(Peristiwa));
  xTaskCreatePinnedToCore(taskNotifier, "notifier", NOTIF_STACK_BYTES, nullptr, 1, nullptr, 0);
}

bool notifierAntrikan(Peristiwa peristiwa) {
  if (!antrean) return false;
  return xQueueSend(antrean, &peristiwa, 0) == pdTRUE;  // 0 = tidak pernah menunggu
}
