#include "telegram_client.h"
#include "config.h"
#include "secrets.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>

static const size_t BALASAN_MAKS_BYTE = 6144;

String telegramJsonEscape(const String& s) {
  String out;
  out.reserve(s.length() + 16);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    switch (c) {
      case '"':  out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n";  break;
      case '\t': out += "\\t";  break;
      case '\r': break;
      default:
        if ((uint8_t)c >= 0x20) out += c;   // karakter kontrol dibuang; UTF-8/emoji aman
    }
  }
  return out;
}

HasilKirim telegramPanggil(const char* metode, const String& jsonBody,
                           String* balasan, unsigned long bacaTimeoutMs) {
  // Pengaman: token masih placeholder
  if (String(TELEGRAM_BOT_TOKEN).startsWith("ISI_")) {
    LOG("Telegram: TELEGRAM_BOT_TOKEN di secrets.h belum diisi\n");
    return HasilKirim::GAGAL_PERMANEN;
  }
  if (WiFi.status() != WL_CONNECTED) {
    LOG("Telegram: WiFi belum konek\n");
    return HasilKirim::GAGAL_SEMENTARA;
  }

  const bool diam = (strcmp(metode, "getUpdates") == 0);  // polling: jangan banjiri log

  WiFiClientSecure client;
  client.setInsecure();  // tanpa verifikasi sertifikat (lihat README untuk opsi lebih aman)

  if (!client.connect(TELEGRAM_HOST, 443, TELEGRAM_TIMEOUT_MS)) {
    LOG("Telegram: gagal konek ke %s\n", TELEGRAM_HOST);
    return HasilKirim::GAGAL_SEMENTARA;
  }

  // HTTP/1.0 supaya server membalas tanpa "chunked" (lebih mudah dibaca)
  client.print(String("POST /bot") + TELEGRAM_BOT_TOKEN + "/" + metode + " HTTP/1.0\r\n" +
               "Host: " + TELEGRAM_HOST + "\r\n" +
               "Content-Type: application/json\r\n" +
               "Content-Length: " + String(jsonBody.length()) + "\r\n" +
               "Connection: close\r\n\r\n" + jsonBody);

  // Baca seluruh balasan (server menutup koneksi setelah selesai)
  String resp;
  resp.reserve(1024);
  unsigned long mulai = millis();
  uint8_t buf[256];
  while ((client.connected() || client.available()) && millis() - mulai < bacaTimeoutMs) {
    int n = client.available();
    if (n > 0) {
      if (n > (int)sizeof(buf)) n = sizeof(buf);
      n = client.read(buf, n);
      for (int i = 0; i < n && resp.length() < BALASAN_MAKS_BYTE; i++) resp += (char)buf[i];
    } else {
      delay(5);
    }
  }
  client.stop();

  int kode = 0;
  if (resp.startsWith("HTTP/")) {
    int spasi = resp.indexOf(' ');
    if (spasi > 0) kode = resp.substring(spasi + 1, spasi + 4).toInt();
  }

  if (balasan) {
    int h = resp.indexOf("\r\n\r\n");
    String body = (h >= 0) ? resp.substring(h + 4) : String("");
    int a = body.indexOf('{');
    int z = body.lastIndexOf('}');
    *balasan = (a >= 0 && z > a) ? body.substring(a, z + 1) : String("");
  }

  if (kode == 200) {
    if (!diam) LOG("Telegram: %s OK\n", metode);
    return HasilKirim::OK;
  }

  LOG("Telegram: %s -> HTTP %d\n", metode, kode);

  if (kode == 401 || kode == 404) {
    LOG(">> %d = TELEGRAM_BOT_TOKEN salah/dicabut. Cek token dari BotFather.\n", kode);
    return HasilKirim::GAGAL_PERMANEN;
  }
  if (kode == 403) {
    LOG(">> 403 = bot belum pernah kamu /start, atau kamu memblokir bot.\n");
    return HasilKirim::GAGAL_PERMANEN;
  }
  if (kode == 400) {
    LOG(">> 400 = permintaan ditolak (TELEGRAM_CHAT_ID salah, atau pesan tidak valid).\n");
    return HasilKirim::GAGAL_PERMANEN;
  }
  if (kode == 409) {
    LOG(">> 409 = ada program lain yang juga memakai getUpdates / webhook aktif pada bot ini.\n");
  }
  // 429 (terlalu sering), 5xx, atau tidak ada balasan: coba lagi nanti
  return HasilKirim::GAGAL_SEMENTARA;
}

HasilKirim telegramKirimPesan(const String& teks) {
  String body = String("{\"chat_id\":\"") + TELEGRAM_CHAT_ID +
                "\",\"text\":\"" + telegramJsonEscape(teks) + "\"}";
  return telegramPanggil("sendMessage", body);
}
