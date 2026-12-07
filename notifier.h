#pragma once
// Antrean notifikasi + task terpisah (core 0) dengan retry & backoff.
// loop() utama hanya memanggil notifierAntrikan() yang tidak pernah memblokir.
#include <Arduino.h>

enum class Peristiwa : uint8_t { BOOT, PENUH, KOSONG };

// Dipanggil dari task notifier setelah satu pesan selesai diproses (berhasil / menyerah).
typedef void (*NotifHasilCallback)(Peristiwa peristiwa, bool sukses);

void notifierMulai(NotifHasilCallback callback);
bool notifierAntrikan(Peristiwa peristiwa);   // false jika antrean penuh
