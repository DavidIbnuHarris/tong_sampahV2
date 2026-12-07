#pragma once
// Koneksi WiFi yang tahan putus: menyambung ulang otomatis tanpa memblokir loop().
#include <Arduino.h>

void wifiMulai();                    // panggil sekali di setup(), tidak menunggu koneksi
bool wifiTerhubung();
void wifiPantau();                   // cek & sambung ulang jika perlu (dipanggil dari task notifier)
bool wifiTunggu(unsigned long ms);   // tunggu sampai terhubung (hanya dari task, bukan loop utama)
