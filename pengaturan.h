#pragma once
// Pengaturan yang bisa diubah saat alat berjalan (lewat menu Telegram).
// Nilainya disimpan di flash (NVS) sehingga bertahan setelah mati lampu.
#include <Arduino.h>

void pengaturanMulai();   // panggil sekali di setup(), sebelum tutupMulai()

bool          pengaturanOtomatis();        // true = tutup membuka otomatis saat ada tangan
bool          pengaturanNotifKosong();     // true = kirim pesan "sudah dikosongkan"
uint8_t       pengaturanTahanBukaDetik();
unsigned long pengaturanTahanBukaMs();

void pengaturanSetOtomatis(bool nilai);
void pengaturanSetNotifKosong(bool nilai);
void pengaturanGantiTahanBuka();           // siklus: 2 -> 4 -> 8 -> 15 -> 30 -> 2 ... detik
