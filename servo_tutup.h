#pragma once
// Servo 180 derajat + state machine buka/tutup (tanpa delay, non-blocking).
#include <Arduino.h>

enum class StatusTutup : uint8_t { IDLE, MEMBUKA, TERBUKA, MENUTUP, JEDA };

void tutupMulai();
// Panggil di setiap loop(). `tangan` = hasil deteksiTanganUpdate().
void tutupUpdate(unsigned long now, bool tangan);
// true jika tutup sedang tertutup/diam (aman untuk membaca kapasitas tong)
bool tutupTertutup();

// ---- Dipanggil dari bot Telegram (aman lintas task: hanya menaruh perintah) ----
void tutupPerintahBuka();    // buka dan tahan terbuka sampai ada perintah tutup
void tutupPerintahTutup();   // tutup sekarang
bool tutupManualAktif();     // true jika sedang ditahan terbuka secara manual
const char* tutupNama();     // nama status untuk ditampilkan di Telegram
