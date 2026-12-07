#include "bot.h"
#include "config.h"
#include "secrets.h"
#include "telegram_client.h"
#include "pengaturan.h"
#include "servo_tutup.h"
#include "kapasitas.h"
#include "ultrasonik.h"
#include "notifier.h"
#include <WiFi.h>
#include <ArduinoJson.h>

// ------------------------------------------------------------
// Label tombol (dipakai untuk membuat keyboard DAN mengenali pesan masuk)
// ------------------------------------------------------------
static const char* BTN_STATUS = "📊 Status";
static const char* BTN_KAP    = "🗑️ Kapasitas";
static const char* BTN_BUKA   = "🔓 Buka Tutup";
static const char* BTN_TUTUP  = "🔒 Tutup";
static const char* BTN_SET    = "⚙️ Pengaturan";
static const char* BTN_BANTU  = "❓ Bantuan";

static long long offsetUpdate    = 0;
static bool      pertamaKali     = true;   // lewati pesan lama saat baru menyala
static bool      perintahTerdaftar = false;

// ------------------------------------------------------------
// Pembantu umum
// ------------------------------------------------------------
static String ll(long long v) {
  char b[24];
  snprintf(b, sizeof(b), "%lld", v);
  return String(b);
}

static String formatDurasi(unsigned long detik) {
  unsigned long h = detik / 86400UL;
  unsigned long j = (detik % 86400UL) / 3600UL;
  unsigned long m = (detik % 3600UL) / 60UL;
  String s;
  if (h) s += String(h) + " hari ";
  if (h || j) s += String(j) + " jam ";
  s += String(m) + " menit";
  return s;
}

static int persenIsi(float jarak) {
  float p = (TINGGI_TONG_CM - jarak) / (TINGGI_TONG_CM - JARAK_PENUH_CM) * 100.0f;
  if (p < 0) p = 0;
  if (p > 100) p = 100;
  return (int)(p + 0.5f);
}

static String bar(int persen) {
  int isi = (persen + 5) / 10;  // 0..10 kotak
  String s;
  for (int i = 0; i < 10; i++) s += (i < isi) ? "█" : "░";
  return s;
}

static const char* labelSinyal(int rssi) {
  if (rssi >= -60) return "Bagus";
  if (rssi >= -75) return "Cukup";
  return "Lemah";
}

static String onOff(bool v) { return v ? "ON ✅" : "OFF ⛔"; }

// ------------------------------------------------------------
// Keyboard
// ------------------------------------------------------------
static String tombol(const String& teks, const char* data) {
  return String("{\"text\":\"") + telegramJsonEscape(teks) + "\",\"callback_data\":\"" + data + "\"}";
}

// Tombol permanen di bawah kolom ketik
static String keyboardBawah() {
  return String("{\"keyboard\":[[\"") + BTN_STATUS + "\",\"" + BTN_KAP + "\"],[\"" +
         BTN_BUKA + "\",\"" + BTN_TUTUP + "\"],[\"" + BTN_SET + "\",\"" + BTN_BANTU +
         "\"]],\"resize_keyboard\":true,\"is_persistent\":true}";
}

// Menu di dalam pesan
static String menuInline() {
  return String("{\"inline_keyboard\":[") +
         "[" + tombol(BTN_STATUS, "status") + "," + tombol(BTN_KAP, "kap") + "]," +
         "[" + tombol(BTN_BUKA, "buka") + "," + tombol(BTN_TUTUP, "tutup") + "]," +
         "[" + tombol(BTN_SET, "set") + "," + tombol("📶 WiFi", "wifi") + "]," +
         "[" + tombol(BTN_BANTU, "bantuan") + "]]}";
}

static String menuPengaturan() {
  return String("{\"inline_keyboard\":[") +
         "[" + tombol(String("🤖 Mode otomatis: ") + onOff(pengaturanOtomatis()), "set_oto") + "]," +
         "[" + tombol(String("🔔 Notif dikosongkan: ") + onOff(pengaturanNotifKosong()), "set_kosong") + "]," +
         "[" + tombol(String("⏱️ Tahan buka: ") + pengaturanTahanBukaDetik() + " detik", "set_tahan") + "]," +
         "[" + tombol("« Kembali ke menu", "menu") + "]]}";
}

// ------------------------------------------------------------
// Kirim / edit / jawab
// ------------------------------------------------------------
static void kirimTeks(const String& chatId, const String& teks, const String& markup = "") {
  String b = String("{\"chat_id\":\"") + chatId + "\",\"parse_mode\":\"HTML\",\"text\":\"" +
             telegramJsonEscape(teks) + "\"";
  if (markup.length()) b += String(",\"reply_markup\":") + markup;
  b += "}";
  telegramPanggil("sendMessage", b);
}

static void editTeks(const String& chatId, long msgId, const String& teks, const String& markup) {
  String b = String("{\"chat_id\":\"") + chatId + "\",\"message_id\":" + String(msgId) +
             ",\"parse_mode\":\"HTML\",\"text\":\"" + telegramJsonEscape(teks) + "\"";
  if (markup.length()) b += String(",\"reply_markup\":") + markup;
  b += "}";
  telegramPanggil("editMessageText", b);   // gagal "tidak berubah" itu wajar, diabaikan
}

static void jawabCallback(const String& cbId, const String& teks = "") {
  String b = String("{\"callback_query_id\":\"") + cbId + "\"";
  if (teks.length()) b += String(",\"text\":\"") + telegramJsonEscape(teks) + "\"";
  b += "}";
  telegramPanggil("answerCallbackQuery", b);
}

// Daftar perintah yang muncul saat mengetik "/" atau menekan tombol Menu
static void daftarkanPerintah() {
  const char* b =
    "{\"commands\":["
    "{\"command\":\"start\",\"description\":\"Mulai & tampilkan menu\"},"
    "{\"command\":\"menu\",\"description\":\"Tampilkan menu utama\"},"
    "{\"command\":\"status\",\"description\":\"Status lengkap tong\"},"
    "{\"command\":\"kapasitas\",\"description\":\"Seberapa penuh tong\"},"
    "{\"command\":\"buka\",\"description\":\"Buka tutup (ditahan terbuka)\"},"
    "{\"command\":\"tutup\",\"description\":\"Tutup tutup tong\"},"
    "{\"command\":\"pengaturan\",\"description\":\"Ubah pengaturan\"},"
    "{\"command\":\"wifi\",\"description\":\"Info sinyal WiFi\"},"
    "{\"command\":\"tes\",\"description\":\"Kirim pesan tes\"},"
    "{\"command\":\"bantuan\",\"description\":\"Daftar perintah\"}"
    "]}";
  if (telegramPanggil("setMyCommands", String(b)) == HasilKirim::OK) perintahTerdaftar = true;
}

// ------------------------------------------------------------
// Isi pesan
// ------------------------------------------------------------
static String teksKapasitas() {
  float j = kapasitasJarakTerakhir();
  String t = "🗑️ <b>Kapasitas Tong</b>\n\n";
  if (j < 0) {
    t += "Belum ada pembacaan. Sensor hanya membaca saat tutup tertutup.";
    return t;
  }
  int p = persenIsi(j);
  t += bar(p) + " <b>" + String(p) + "%</b>\n";
  t += "Jarak ke sampah: " + String(j, 1) + " cm\n";
  t += "Status: ";
  t += kapasitasPenuh() ? "<b>PENUH 🚨</b> Mohon segera dikosongkan." : "Masih muat ✅";
  unsigned long umur = kapasitasUmurDataMs() / 1000UL;
  t += "\n\n<i>Data " + String(umur) + " detik lalu";
  if (!tutupTertutup()) t += " (tutup sedang terbuka, sensor dijeda)";
  t += "</i>";
  return t;
}

static String teksWifi() {
  int rssi = (int)WiFi.RSSI();
  String t = "📶 <b>WiFi</b>\n\n";
  t += "Jaringan: " + WiFi.SSID() + "\n";
  t += "Sinyal: " + String(rssi) + " dBm (" + labelSinyal(rssi) + ")\n";
  t += "IP: " + WiFi.localIP().toString();
  return t;
}

static String teksStatus() {
  float j = kapasitasJarakTerakhir();
  String t = "📊 <b>Status Tong Sampah</b>\n\n";
  t += "Tutup: <b>" + String(tutupNama()) + "</b>";
  if (tutupManualAktif()) t += " (ditahan manual)";
  t += "\nMode otomatis: " + onOff(pengaturanOtomatis());
  t += "\nKapasitas: ";
  if (j < 0) {
    t += "belum ada data";
  } else {
    t += String(persenIsi(j)) + "% (" + String(j, 1) + " cm)";
    if (kapasitasPenuh()) t += " 🚨 PENUH";
  }
  int rssi = (int)WiFi.RSSI();
  t += "\nWiFi: " + String(rssi) + " dBm (" + labelSinyal(rssi) + ")";
  t += "\nAktif: " + formatDurasi(millis() / 1000UL);
  t += "\nMemori bebas: " + String(ESP.getFreeHeap() / 1024) + " KB";
  return t;
}

static String teksBantuan() {
  return String("❓ <b>Bantuan</b>\n\n"
                "Pakai tombol di bawah, atau ketik perintah:\n\n"
                "/status - status lengkap\n"
                "/kapasitas - seberapa penuh tong\n"
                "/buka - buka tutup &amp; tahan terbuka\n"
                "/tutup - tutup tutup tong\n"
                "/pengaturan - ubah pengaturan\n"
                "/wifi - info sinyal WiFi\n"
                "/tes - kirim pesan tes\n"
                "/menu - menu utama\n\n"
                "Tutup yang dibuka manual akan menutup sendiri setelah ") +
         String(BUKA_MANUAL_MAKS_MS / 60000UL) + " menit.";
}

static const char* TEKS_MENU = "🗑️ <b>Menu Tong Sampah</b>\nPilih salah satu:";
static const char* TEKS_SET  = "⚙️ <b>Pengaturan</b>\nKetuk tombol untuk mengubah.";

// ------------------------------------------------------------
// Aksi
// ------------------------------------------------------------
static void aksiMulai(const String& chatId) {
  kirimTeks(chatId,
            "👋 <b>Halo! Saya bot Tong Sampah Otomatis.</b>\n\n"
            "Saya akan memberi tahu kalau tong penuh, dan kamu bisa mengontrol tutup dari sini. "
            "Gunakan tombol di bawah atau menu berikut.",
            keyboardBawah());
  kirimTeks(chatId, TEKS_MENU, menuInline());
}

static void aksiBuka(const String& chatId) {
  tutupPerintahBuka();
  kirimTeks(chatId, String("🔓 Tutup dibuka dan ditahan terbuka.\nTekan <b>") + BTN_TUTUP +
                    "</b> untuk menutup.");
}

static void aksiTutup(const String& chatId) {
  tutupPerintahTutup();
  kirimTeks(chatId, "🔒 Menutup tutup tong...");
}

static void aksiTes(const String& chatId) {
  kirimTeks(chatId, "✅ Tes berhasil. Bot terhubung dan bisa mengirim pesan.");
}

// ------------------------------------------------------------
// Penanganan pesan & tombol
// ------------------------------------------------------------
static void tanganiPesan(const String& chatId, String teks) {
  teks.trim();
  String cmd = teks;
  if (cmd.startsWith("/")) {
    int sp = cmd.indexOf(' ');
    if (sp > 0) cmd = cmd.substring(0, sp);
    int at = cmd.indexOf('@');
    if (at > 0) cmd = cmd.substring(0, at);
    cmd.toLowerCase();
  }

  if (cmd == "/start")                                   aksiMulai(chatId);
  else if (cmd == "/menu")                               kirimTeks(chatId, TEKS_MENU, menuInline());
  else if (cmd == "/status" || teks == BTN_STATUS)       kirimTeks(chatId, teksStatus(), menuInline());
  else if (cmd == "/kapasitas" || teks == BTN_KAP)       kirimTeks(chatId, teksKapasitas());
  else if (cmd == "/buka" || teks == BTN_BUKA)           aksiBuka(chatId);
  else if (cmd == "/tutup" || teks == BTN_TUTUP)         aksiTutup(chatId);
  else if (cmd == "/pengaturan" || teks == BTN_SET)      kirimTeks(chatId, TEKS_SET, menuPengaturan());
  else if (cmd == "/wifi")                               kirimTeks(chatId, teksWifi());
  else if (cmd == "/tes")                                aksiTes(chatId);
  else if (cmd == "/bantuan" || cmd == "/help" || teks == BTN_BANTU)
                                                         kirimTeks(chatId, teksBantuan());
  else kirimTeks(chatId, "Perintah tidak dikenal. Ketik /menu atau /bantuan.", menuInline());
}

static void tanganiCallback(const String& cbId, const String& chatId, long msgId, const String& d) {
  if (d == "status")        { jawabCallback(cbId); kirimTeks(chatId, teksStatus(), menuInline()); }
  else if (d == "kap")      { jawabCallback(cbId); kirimTeks(chatId, teksKapasitas()); }
  else if (d == "wifi")     { jawabCallback(cbId); kirimTeks(chatId, teksWifi()); }
  else if (d == "bantuan")  { jawabCallback(cbId); kirimTeks(chatId, teksBantuan()); }
  else if (d == "buka")     { jawabCallback(cbId, "Membuka tutup..."); aksiBuka(chatId); }
  else if (d == "tutup")    { jawabCallback(cbId, "Menutup tutup..."); aksiTutup(chatId); }
  else if (d == "set")      { jawabCallback(cbId); editTeks(chatId, msgId, TEKS_SET, menuPengaturan()); }
  else if (d == "menu")     { jawabCallback(cbId); editTeks(chatId, msgId, TEKS_MENU, menuInline()); }
  else if (d == "set_oto") {
    pengaturanSetOtomatis(!pengaturanOtomatis());
    jawabCallback(cbId, String("Mode otomatis ") + (pengaturanOtomatis() ? "aktif" : "mati"));
    editTeks(chatId, msgId, TEKS_SET, menuPengaturan());
  } else if (d == "set_kosong") {
    pengaturanSetNotifKosong(!pengaturanNotifKosong());
    jawabCallback(cbId, String("Notif dikosongkan ") + (pengaturanNotifKosong() ? "aktif" : "mati"));
    editTeks(chatId, msgId, TEKS_SET, menuPengaturan());
  } else if (d == "set_tahan") {
    pengaturanGantiTahanBuka();
    jawabCallback(cbId, String("Tahan buka: ") + pengaturanTahanBukaDetik() + " detik");
    editTeks(chatId, msgId, TEKS_SET, menuPengaturan());
  } else {
    jawabCallback(cbId);
  }
}

static bool diizinkan(const String& chatId) {
  return chatId == String(TELEGRAM_CHAT_ID);
}

// ------------------------------------------------------------
// Polling
// ------------------------------------------------------------
HasilKirim botPoll() {
  if (!perintahTerdaftar) daftarkanPerintah();

  String body = String("{\"limit\":1,\"timeout\":") + String(pertamaKali ? 0 : BOT_LONGPOLL_DETIK) +
                ",\"allowed_updates\":[\"message\",\"callback_query\"]";
  if (pertamaKali)            body += ",\"offset\":-1";
  else if (offsetUpdate > 0)  body += String(",\"offset\":") + ll(offsetUpdate);
  body += "}";

  String resp;
  HasilKirim h = telegramPanggil("getUpdates", body, &resp,
                                 (unsigned long)BOT_LONGPOLL_DETIK * 1000UL + TELEGRAM_TIMEOUT_MS);
  if (h != HasilKirim::OK) return h;

  JsonDocument filter;
  filter["ok"] = true;
  filter["result"][0]["update_id"] = true;
  filter["result"][0]["message"]["chat"]["id"] = true;
  filter["result"][0]["message"]["text"] = true;
  filter["result"][0]["callback_query"]["id"] = true;
  filter["result"][0]["callback_query"]["data"] = true;
  filter["result"][0]["callback_query"]["message"]["message_id"] = true;
  filter["result"][0]["callback_query"]["message"]["chat"]["id"] = true;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, resp, DeserializationOption::Filter(filter));
  if (err) {
    LOG("Bot: JSON tidak terbaca (%s)\n", err.c_str());
    // Jangan macet di update yang sama: lompati jika update_id bisa ditemukan
    int p = resp.indexOf("\"update_id\":");
    if (p >= 0) offsetUpdate = atoll(resp.c_str() + p + 12) + 1;
    return HasilKirim::GAGAL_SEMENTARA;
  }

  for (JsonObject u : doc["result"].as<JsonArray>()) {
    long long id = u["update_id"].as<long long>();
    if (id + 1 > offsetUpdate) offsetUpdate = id + 1;
    if (pertamaKali) continue;   // pesan lama saat alat baru menyala: abaikan

    JsonObject m = u["message"];
    if (!m.isNull()) {
      String chatId = ll(m["chat"]["id"].as<long long>());
      String teks = String((const char*)(m["text"] | ""));
      if (!diizinkan(chatId)) {
        LOG("Bot: pesan dari chat tidak dikenal %s diabaikan\n", chatId.c_str());
        kirimTeks(chatId, "⛔ Kamu tidak punya akses ke tong ini.\nID chat kamu: " + chatId);
      } else if (teks.length()) {
        LOG("Bot: pesan \"%s\"\n", teks.c_str());
        tanganiPesan(chatId, teks);
      }
      continue;
    }

    JsonObject cq = u["callback_query"];
    if (!cq.isNull()) {
      String cbId   = String((const char*)(cq["id"] | ""));
      String data   = String((const char*)(cq["data"] | ""));
      String chatId = ll(cq["message"]["chat"]["id"].as<long long>());
      long   msgId  = cq["message"]["message_id"].as<long>();
      if (!diizinkan(chatId)) {
        jawabCallback(cbId, "Tidak punya akses");
      } else {
        LOG("Bot: tombol \"%s\"\n", data.c_str());
        tanganiCallback(cbId, chatId, msgId, data);
      }
    }
  }

  pertamaKali = false;
  return HasilKirim::OK;
}
