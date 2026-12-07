#pragma once
// ============================================================
// config.h - SEMUA pengaturan ada di sini (pin, jarak, waktu).
// Kalau mau menyetel perilaku alat, cukup ubah file ini saja.
// ============================================================
#include <Arduino.h>

// ---------- Debug ----------
// 1 = tampilkan log di Serial Monitor, 0 = diam (hemat CPU)
#define DEBUG_SERIAL 1
#if DEBUG_SERIAL
  #define LOG(...) Serial.printf(__VA_ARGS__)
#else
  #define LOG(...) do {} while (0)
#endif

// ---------- Pin ----------
constexpr uint8_t PIN_TRIG_LUAR  = 5;
constexpr uint8_t PIN_ECHO_LUAR  = 18;
constexpr uint8_t PIN_TRIG_DALAM = 19;
constexpr uint8_t PIN_ECHO_DALAM = 21;
constexpr uint8_t PIN_SERVO      = 4;

// ---------- Servo 180 derajat ----------
constexpr int SERVO_SUDUT_TUTUP = 0;    // posisi tutup
constexpr int SERVO_SUDUT_BUKA  = 90;   // posisi buka (naikkan, mis. 100-120, jika tutup kurang terbuka lebar)

// Servo digerakkan bertahap (tidak melompat) supaya arus tidak drop mendadak
// dan tutup tidak membanting. Makin kecil langkah / makin besar jeda = makin halus & lambat.
constexpr int           SERVO_LANGKAH_DERAJAT = 3;     // derajat per langkah
constexpr unsigned long SERVO_LANGKAH_MS      = 15;    // jeda antar langkah (90 derajat ~ 450 ms)
constexpr unsigned long SERVO_WAKTU_SETTLE_MS = 200;   // waktu tunggu setelah sampai target
// true  = servo dilepas saat diam (tidak berdengung, hemat daya, tapi tutup tidak "dikunci")
// false = servo tetap menahan posisi (disarankan untuk tutup yang ringan)
constexpr bool          SERVO_LEPAS_SAAT_DIAM = false;
// Tes buka-tutup sekali saat alat menyala (matikan jika sudah beres)
constexpr bool          TES_SERVO_SAAT_START  = true;

// ---------- Perilaku tutup ----------
// Nilai awal; durasi tahan buka bisa diubah lewat menu Pengaturan di Telegram.
constexpr unsigned long TAHAN_BUKA_MS    = 4000;  // lama tutup terbuka setelah tangan hilang
constexpr unsigned long JEDA_SETELAH_MS  = 800;   // jeda sebelum bisa dipicu lagi
// true = jika ada tangan saat tutup sedang menutup, tutup langsung membuka lagi
constexpr bool          BUKA_ULANG_SAAT_MENUTUP = true;
// Pengaman: tutup yang dibuka manual lewat Telegram akan menutup sendiri setelah ini
constexpr unsigned long BUKA_MANUAL_MAKS_MS = 300000;  // 5 menit

// ---------- Sensor tangan (ultrasonik luar) ----------
constexpr float         JARAK_TANGAN_CM       = 15;    // tangan dianggap ada jika <= nilai ini
constexpr unsigned long TANGAN_INTERVAL_MS    = 50;    // seberapa sering dicek
constexpr uint8_t       TANGAN_HIT_VALID      = 2;     // butuh N pembacaan berturut-turut
constexpr uint32_t      SENSOR_LUAR_TIMEOUT_US = 4000; // ~68 cm

// ---------- Sensor kapasitas (ultrasonik dalam) ----------
constexpr float         JARAK_PENUH_CM        = 5;     // penuh jika <= nilai ini
constexpr float         JARAK_KOSONG_CM       = 15;    // dianggap kosong lagi jika > nilai ini
// Jarak sensor dalam ke dasar tong saat KOSONG (cm). Dipakai menghitung persen di Telegram.
// Ukur sendiri lewat Serial Monitor ("Jarak Sampah") saat tong kosong lalu isi di sini.
constexpr float         TINGGI_TONG_CM        = 30;
constexpr unsigned long KAPASITAS_INTERVAL_MS = 500;
constexpr uint8_t       KAPASITAS_HIT_PENUH   = 3;     // 3 pembacaan berturut-turut (~1,5 dtk)
constexpr uint8_t       KAPASITAS_HIT_KOSONG  = 5;     // 5 pembacaan berturut-turut (~2,5 dtk)
constexpr uint32_t      SENSOR_DALAM_TIMEOUT_US = 6000; // ~102 cm
// Jika tong sangat dalam sehingga saat kosong sensor tidak mendapat pantulan,
// ubah ke true. Default false supaya "tidak ada pantulan" tidak dianggap kosong
// (mencegah notifikasi berulang akibat pembacaan gagal sesaat).
constexpr bool          KOSONG_JIKA_TIDAK_ADA_PANTULAN = false;
// Jarak minimal antar percobaan kirim notifikasi PENUH jika sebelumnya gagal total
constexpr unsigned long KAPASITAS_JEDA_COBA_ULANG_MS = 60000;
// Nilai awal pesan "sudah dikosongkan" (bisa diubah lewat menu Pengaturan di Telegram)
constexpr bool          NOTIF_KOSONG_AKTIF    = true;

// ---------- WiFi ----------
constexpr unsigned long WIFI_COBA_ULANG_MS = 20000; // paksa sambung ulang jika terputus selama ini
constexpr unsigned long WIFI_TUNGGU_MS     = 15000; // lama menunggu WiFi sebelum satu percobaan kirim

// ---------- Telegram & notifier ----------
constexpr const char*   TELEGRAM_HOST       = "api.telegram.org";
constexpr unsigned long TELEGRAM_TIMEOUT_MS = 8000;
constexpr uint8_t       NOTIF_MAKS_PERCOBAAN = 6;     // untuk pesan PENUH (pesan lain 2x)
constexpr unsigned long NOTIF_RETRY_AWAL_MS  = 5000;  // jeda sebelum percobaan ulang (dilipat dua tiap gagal)
constexpr unsigned long NOTIF_RETRY_MAKS_MS  = 60000;
constexpr uint8_t       NOTIF_ANTREAN_PANJANG = 4;
constexpr uint32_t      NOTIF_STACK_BYTES    = 16384; // TLS + JSON butuh stack besar

// ---------- Bot Telegram (menu & perintah) ----------
// Lama menunggu pesan baru per putaran (long polling). Makin kecil = notifikasi PENUH
// bisa tertunda lebih singkat, tapi koneksi HTTPS lebih sering dibuka ulang.
constexpr uint8_t       BOT_LONGPOLL_DETIK   = 5;
