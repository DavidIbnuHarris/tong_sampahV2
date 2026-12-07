#pragma once
// Deteksi tangan memakai sensor ultrasonik luar.
#include <Arduino.h>

void deteksiTanganMulai();
// Panggil di setiap loop(). Mengembalikan true selama tangan terdeteksi stabil.
bool deteksiTanganUpdate(unsigned long now);
