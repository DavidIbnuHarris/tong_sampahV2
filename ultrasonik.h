#pragma once
// Driver sederhana sensor ultrasonik HC-SR04 (dipakai oleh sensor luar & dalam).
#include <Arduino.h>

constexpr float JARAK_TIDAK_ADA = -1.0f;  // dikembalikan jika tidak ada pantulan

struct Ultrasonik {
  uint8_t  trig;
  uint8_t  echo;
  uint32_t timeoutUs;  // kecil = sensor cepat menyerah jika tidak ada pantulan
};

void  ultrasonikMulai(const Ultrasonik& u);
float ultrasonikBaca(const Ultrasonik& u);   // cm, atau JARAK_TIDAK_ADA
