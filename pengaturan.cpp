#include "pengaturan.h"
#include "config.h"
#include <Preferences.h>

static const uint8_t PILIHAN_TAHAN[] = {2, 4, 8, 15, 30};
static const uint8_t JUMLAH_PILIHAN  = sizeof(PILIHAN_TAHAN) / sizeof(PILIHAN_TAHAN[0]);

static volatile bool    otomatis    = true;
static volatile bool    notifKosong = NOTIF_KOSONG_AKTIF;
static volatile uint8_t tahanDetik  = (uint8_t)(TAHAN_BUKA_MS / 1000);

static void simpan() {
  Preferences pref;
  if (!pref.begin("tong", false)) return;
  pref.putBool("oto", otomatis);
  pref.putBool("kosong", notifKosong);
  pref.putUChar("tahan", tahanDetik);
  pref.end();
}

void pengaturanMulai() {
  Preferences pref;
  if (pref.begin("tong", true)) {
    otomatis    = pref.getBool("oto", true);
    notifKosong = pref.getBool("kosong", NOTIF_KOSONG_AKTIF);
    tahanDetik  = pref.getUChar("tahan", (uint8_t)(TAHAN_BUKA_MS / 1000));
    pref.end();
  }
  LOG("Pengaturan: otomatis=%d, notifKosong=%d, tahanBuka=%u dtk\n",
      (int)otomatis, (int)notifKosong, (unsigned)tahanDetik);
}

bool          pengaturanOtomatis()        { return otomatis; }
bool          pengaturanNotifKosong()     { return notifKosong; }
uint8_t       pengaturanTahanBukaDetik()  { return tahanDetik; }
unsigned long pengaturanTahanBukaMs()     { return (unsigned long)tahanDetik * 1000UL; }

void pengaturanSetOtomatis(bool nilai)    { otomatis = nilai;    simpan(); }
void pengaturanSetNotifKosong(bool nilai) { notifKosong = nilai; simpan(); }

void pengaturanGantiTahanBuka() {
  uint8_t berikut = PILIHAN_TAHAN[0];
  for (uint8_t i = 0; i < JUMLAH_PILIHAN; i++) {
    if (PILIHAN_TAHAN[i] == tahanDetik) {
      berikut = PILIHAN_TAHAN[(i + 1) % JUMLAH_PILIHAN];
      break;
    }
  }
  tahanDetik = berikut;
  simpan();
}
