#include "servo_tutup.h"
#include "config.h"
#include "pengaturan.h"
#include <ESP32Servo.h>

static Servo servo;
static StatusTutup status = StatusTutup::IDLE;
static unsigned long tStatus = 0;

static int sudutSekarang = SERVO_SUDUT_TUTUP;
static int sudutTarget   = SERVO_SUDUT_TUTUP;
static unsigned long tLangkah = 0;
static unsigned long tTiba = 0;   // kapan servo sampai di target

// Perintah dari Telegram (diisi oleh task notifier, dibaca oleh loop utama)
static volatile uint8_t perintah = 0;   // 0 = tidak ada, 1 = buka & tahan, 2 = tutup
static bool tahanManual = false;
static unsigned long tManual = 0;

// ---------- Servo ----------
static void pastikanTerpasang() {
  if (!servo.attached()) {
    servo.attach(PIN_SERVO);
    servo.write(sudutSekarang);  // tahan posisi terakhir, jangan melompat
  }
}

static void setTarget(int sudut) {
  sudutTarget = sudut;
  if (sudut == sudutSekarang) tTiba = millis();
}

// Gerakkan servo selangkah demi selangkah. Mengembalikan true jika sudah
// sampai target DAN sudah menunggu waktu settle.
static bool servoUpdate(unsigned long now) {
  if (sudutSekarang != sudutTarget) {
    if (now - tLangkah >= SERVO_LANGKAH_MS) {
      tLangkah = now;
      pastikanTerpasang();
      int selisih = sudutTarget - sudutSekarang;
      int jarak = (selisih > 0) ? selisih : -selisih;
      int langkah = (jarak < SERVO_LANGKAH_DERAJAT) ? jarak : SERVO_LANGKAH_DERAJAT;
      sudutSekarang += (selisih > 0) ? langkah : -langkah;
      servo.write(sudutSekarang);
      if (sudutSekarang == sudutTarget) tTiba = now;
    }
    return false;
  }

  bool selesai = (now - tTiba >= SERVO_WAKTU_SETTLE_MS);
  if (selesai && SERVO_LEPAS_SAAT_DIAM && servo.attached()) servo.detach();
  return selesai;
}

// Dipakai hanya saat setup (boleh blocking)
static void geserBlocking(int sudut) {
  setTarget(sudut);
  while (!servoUpdate(millis())) delay(2);
}

// ---------- State machine ----------
static void ganti(StatusTutup s, unsigned long now) {
  status = s;
  tStatus = now;
  switch (s) {
    case StatusTutup::MEMBUKA: LOG("Tutup: MEMBUKA\n"); break;
    case StatusTutup::TERBUKA: LOG("Tutup: TERBUKA\n"); break;
    case StatusTutup::MENUTUP: LOG("Tutup: MENUTUP\n"); break;
    default: break;
  }
}

void tutupMulai() {
  // Wajib untuk library ESP32Servo versi lama (aman untuk versi baru)
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  servo.setPeriodHertz(50);

  sudutSekarang = SERVO_SUDUT_TUTUP;
  sudutTarget   = SERVO_SUDUT_TUTUP;
  pastikanTerpasang();
  delay(SERVO_WAKTU_SETTLE_MS + 300);

  if (TES_SERVO_SAAT_START) {
    LOG("Tes servo...\n");
    geserBlocking(SERVO_SUDUT_BUKA);
    delay(300);
    geserBlocking(SERVO_SUDUT_TUTUP);
    LOG("Tes servo selesai\n");
  }

  status = StatusTutup::IDLE;
  tStatus = millis();
}

void tutupUpdate(unsigned long now, bool tangan) {
  bool selesai = servoUpdate(now);

  // ---- Perintah manual dari Telegram ----
  uint8_t cmd = perintah;
  if (cmd) {
    perintah = 0;
    if (cmd == 1) {                       // buka & tahan
      tahanManual = true;
      tManual = now;
      if (status != StatusTutup::TERBUKA && status != StatusTutup::MEMBUKA) {
        setTarget(SERVO_SUDUT_BUKA);
        ganti(StatusTutup::MEMBUKA, now);
        selesai = false;                  // hasil servoUpdate di atas sudah basi
      }
    } else if (cmd == 2) {                // tutup
      tahanManual = false;
      if (status == StatusTutup::TERBUKA || status == StatusTutup::MEMBUKA) {
        setTarget(SERVO_SUDUT_TUTUP);
        ganti(StatusTutup::MENUTUP, now);
        selesai = false;
      }
    }
  }

  switch (status) {
    case StatusTutup::IDLE:
      if (tangan) {
        setTarget(SERVO_SUDUT_BUKA);
        ganti(StatusTutup::MEMBUKA, now);
      }
      break;

    case StatusTutup::MEMBUKA:
      if (selesai) ganti(StatusTutup::TERBUKA, now);
      break;

    case StatusTutup::TERBUKA:
      if (tahanManual) {
        tStatus = now;  // ditahan manual: jangan menutup sendiri
        if (now - tManual >= BUKA_MANUAL_MAKS_MS) {
          tahanManual = false;  // pengaman: setelah batas ini tutup menutup sendiri
          LOG("Tutup: batas buka manual habis\n");
        }
      } else if (tangan) {
        tStatus = now;  // tangan masih ada, perpanjang waktu terbuka
      } else if (now - tStatus >= pengaturanTahanBukaMs()) {
        setTarget(SERVO_SUDUT_TUTUP);
        ganti(StatusTutup::MENUTUP, now);
      }
      break;

    case StatusTutup::MENUTUP:
      if (BUKA_ULANG_SAAT_MENUTUP && tangan) {
        setTarget(SERVO_SUDUT_BUKA);  // ada tangan di jalur tutup, buka lagi
        ganti(StatusTutup::MEMBUKA, now);
      } else if (selesai) {
        status = StatusTutup::JEDA;
        tStatus = now;
      }
      break;

    case StatusTutup::JEDA:
      if (now - tStatus >= JEDA_SETELAH_MS) status = StatusTutup::IDLE;
      break;
  }
}

bool tutupTertutup() {
  return status == StatusTutup::IDLE || status == StatusTutup::JEDA;
}

void tutupPerintahBuka()  { perintah = 1; }
void tutupPerintahTutup() { perintah = 2; }
bool tutupManualAktif()   { return tahanManual; }

const char* tutupNama() {
  switch (status) {
    case StatusTutup::IDLE:    return "Tertutup";
    case StatusTutup::MEMBUKA: return "Sedang membuka";
    case StatusTutup::TERBUKA: return "Terbuka";
    case StatusTutup::MENUTUP: return "Sedang menutup";
    case StatusTutup::JEDA:    return "Tertutup";
  }
  return "?";
}
