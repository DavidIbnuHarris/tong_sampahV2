// ============================================================
// Tong Sampah Otomatis (ESP32 + servo 180 derajat + 2x HC-SR04 + Telegram)
//
// Alur program ada di sini; detailnya ada di modul:
//   config.h            semua pengaturan (pin, jarak, waktu)
//   secrets.h           WiFi & token Telegram (JANGAN dibagikan)
//   pengaturan.*        pengaturan yang bisa diubah lewat Telegram (disimpan di flash)
//   ultrasonik.*        driver sensor HC-SR04
//   deteksi_tangan.*    sensor luar -> ada tangan atau tidak
//   servo_tutup.*       servo + state machine buka/tutup
//   kapasitas.*         sensor dalam -> penuh/kosong + anti-spam
//   wifi_manager.*      koneksi WiFi yang tahan putus
//   telegram_client.*   panggil Bot API Telegram (HTTPS/JSON)
//   bot.*               menu, tombol shortcut, dan perintah Telegram
//   notifier.*          antrean notifikasi + polling bot di task terpisah
// ============================================================
#include "config.h"
#include "pengaturan.h"
#include "deteksi_tangan.h"
#include "servo_tutup.h"
#include "kapasitas.h"
#include "wifi_manager.h"
#include "notifier.h"

// Penghubung: hasil notifikasi dilaporkan kembali ke modul kapasitas
static void saatNotifSelesai(Peristiwa peristiwa, bool sukses) {
  kapasitasLaporHasil(peristiwa, sukses);
}

void setup() {
  Serial.begin(115200);
  delay(200);
  LOG("\n=== Tong Sampah Otomatis ===\n");

  pengaturanMulai();     // baca pengaturan tersimpan (mode otomatis, durasi, dll.)
  tutupMulai();          // servo ke posisi tutup (+ tes jika diaktifkan)
  deteksiTanganMulai();
  kapasitasMulai();

  wifiMulai();           // tidak menunggu: tong tetap bisa buka-tutup walau WiFi belum konek
  notifierMulai(saatNotifSelesai);
  notifierAntrikan(Peristiwa::BOOT);
}

void loop() {
  unsigned long now = millis();

  bool tangan = deteksiTanganUpdate(now);
  // Jika mode otomatis dimatikan lewat Telegram, tangan diabaikan (tutup hanya dari perintah)
  tutupUpdate(now, tangan && pengaturanOtomatis());
  kapasitasUpdate(now, tutupTertutup());
}
