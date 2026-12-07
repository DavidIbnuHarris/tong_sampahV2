#pragma once
// Deteksi tong penuh/kosong (ultrasonik dalam) dengan histeresis dan anti-spam notifikasi.
#include <Arduino.h>
#include "notifier.h"

void kapasitasMulai();
// Panggil di setiap loop(). Sensor hanya dibaca saat tutup tertutup.
void kapasitasUpdate(unsigned long now, bool tutupTertutup);
// Dihubungkan ke notifier: dipanggil setelah notifikasi selesai (sukses/gagal).
void kapasitasLaporHasil(Peristiwa peristiwa, bool sukses);

// ---- Untuk ditampilkan di bot Telegram ----
float         kapasitasJarakTerakhir();  // cm, atau JARAK_TIDAK_ADA (-1) jika belum ada data
bool          kapasitasPenuh();          // status penuh saat ini (sudah melewati filter)
unsigned long kapasitasUmurDataMs();     // berapa lama sejak pembacaan valid terakhir (0 jika belum ada)
