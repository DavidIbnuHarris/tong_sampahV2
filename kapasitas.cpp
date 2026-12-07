#include "kapasitas.h"
#include "config.h"
#include "pengaturan.h"
#include "ultrasonik.h"

static const Ultrasonik sensor = {PIN_TRIG_DALAM, PIN_ECHO_DALAM, SENSOR_DALAM_TIMEOUT_US};

// BELUM     = belum ada notifikasi PENUH untuk kondisi penuh saat ini
// MENUNGGU  = notifikasi sedang diproses task notifier
// TERKIRIM  = sudah terkirim; baru bisa kirim lagi setelah tong dikosongkan
enum class StatusNotif : uint8_t { BELUM, MENUNGGU, TERKIRIM };
static volatile StatusNotif statusNotif = StatusNotif::BELUM;

static unsigned long tBaca = 0;
static unsigned long tCobaKirim = 0;
static bool pernahCobaKirim = false;
static uint8_t hitPenuh = 0;
static uint8_t hitKosong = 0;

// Data untuk bot Telegram
static volatile float jarakTerakhir = JARAK_TIDAK_ADA;
static volatile unsigned long tJarakTerakhir = 0;
static volatile bool sudahAdaData = false;
static volatile bool penuh = false;

void kapasitasMulai() {
  ultrasonikMulai(sensor);
}

void kapasitasLaporHasil(Peristiwa peristiwa, bool sukses) {
  if (peristiwa == Peristiwa::PENUH) {
    // Gagal total -> kembali BELUM supaya dicoba lagi (dengan jeda)
    statusNotif = sukses ? StatusNotif::TERKIRIM : StatusNotif::BELUM;
  }
}

float kapasitasJarakTerakhir() { return sudahAdaData ? jarakTerakhir : JARAK_TIDAK_ADA; }
bool  kapasitasPenuh()         { return penuh; }
unsigned long kapasitasUmurDataMs() {
  return sudahAdaData ? (millis() - tJarakTerakhir) : 0;
}

void kapasitasUpdate(unsigned long now, bool tutupTertutup) {
  if (!tutupTertutup || now - tBaca < KAPASITAS_INTERVAL_MS) return;
  tBaca = now;

  float j = ultrasonikBaca(sensor);
  bool valid = (j > 0);

  if (valid) {
    LOG("Jarak Sampah: %.1f cm\n", j);
    jarakTerakhir = j;
    tJarakTerakhir = now;
    sudahAdaData = true;
  } else {
    LOG("Jarak Sampah: tidak ada pantulan\n");
  }

  if (valid && j <= JARAK_PENUH_CM) {
    if (hitPenuh < 255) hitPenuh++;
    hitKosong = 0;
  } else if ((valid && j > JARAK_KOSONG_CM) || (!valid && KOSONG_JIKA_TIDAK_ADA_PANTULAN)) {
    if (hitKosong < 255) hitKosong++;
    hitPenuh = 0;
  } else if (valid) {
    // zona tengah (antara penuh dan kosong): histeresis, status tidak berubah
    hitPenuh = 0;
    hitKosong = 0;
  }
  // pembacaan gagal sesaat (tanpa pantulan) diabaikan: tidak mereset hitungan
  // dan TIDAK dianggap "sudah dikosongkan" (ini sebelumnya bisa memicu notifikasi ganda)

  if (hitPenuh >= KAPASITAS_HIT_PENUH) penuh = true;
  if (hitKosong >= KAPASITAS_HIT_KOSONG) penuh = false;

  // ---- Penuh: kirim notifikasi ----
  if (hitPenuh >= KAPASITAS_HIT_PENUH && statusNotif == StatusNotif::BELUM &&
      (!pernahCobaKirim || now - tCobaKirim >= KAPASITAS_JEDA_COBA_ULANG_MS)) {
    pernahCobaKirim = true;
    tCobaKirim = now;
    statusNotif = StatusNotif::MENUNGGU;   // set DULU sebelum antri (callback bisa datang kapan saja)
    if (notifierAntrikan(Peristiwa::PENUH)) {
      LOG("Tong penuh -> notifikasi diantrikan\n");
    } else {
      statusNotif = StatusNotif::BELUM;    // antrean penuh, coba lagi nanti
    }
  }

  // ---- Dikosongkan: siapkan notifikasi berikutnya ----
  if (hitKosong >= KAPASITAS_HIT_KOSONG && statusNotif == StatusNotif::TERKIRIM) {
    statusNotif = StatusNotif::BELUM;
    LOG("Tong sudah dikosongkan\n");
    if (pengaturanNotifKosong()) notifierAntrikan(Peristiwa::KOSONG);
  }
}
