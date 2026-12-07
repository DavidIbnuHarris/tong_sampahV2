#pragma once
// Bot Telegram interaktif: menu /start, tombol shortcut, perintah, dan pengaturan.
// Dipanggil berulang dari task notifier (core 0), TIDAK dari loop() utama.
#include <Arduino.h>
#include "telegram_client.h"

// Satu putaran long-polling (menunggu pesan maksimal BOT_LONGPOLL_DETIK detik),
// lalu memproses perintah yang masuk. Mengembalikan hasil panggilan getUpdates.
HasilKirim botPoll();
