#pragma once
// Lapisan paling bawah Telegram: panggil satu metode Bot API lewat HTTPS (JSON).
// Tidak tahu apa-apa soal sensor, menu, atau retry (itu tugas notifier dan bot).
#include <Arduino.h>
#include "config.h"

enum class HasilKirim : uint8_t {
  OK,
  GAGAL_SEMENTARA,  // jaringan/server bermasalah -> layak dicoba lagi
  GAGAL_PERMANEN    // token/chat id salah -> mencoba lagi percuma
};

// Panggil metode Bot API (mis. "sendMessage") dengan body JSON.
// `balasan` (opsional) diisi JSON balasan server. `bacaTimeoutMs` = batas menunggu balasan.
HasilKirim telegramPanggil(const char* metode, const String& jsonBody,
                           String* balasan = nullptr,
                           unsigned long bacaTimeoutMs = TELEGRAM_TIMEOUT_MS);

// Kirim satu pesan teks biasa ke TELEGRAM_CHAT_ID (dipakai notifier).
HasilKirim telegramKirimPesan(const String& teks);

// Escape teks agar aman ditaruh di dalam string JSON.
String telegramJsonEscape(const String& s);
