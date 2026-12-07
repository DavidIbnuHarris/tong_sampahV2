#include "deteksi_tangan.h"
#include "config.h"
#include "ultrasonik.h"

static const Ultrasonik sensor = {PIN_TRIG_LUAR, PIN_ECHO_LUAR, SENSOR_LUAR_TIMEOUT_US};

static unsigned long tBaca = 0;
static unsigned long tLog = 0;
static uint8_t hit = 0;
static bool adaTangan = false;

void deteksiTanganMulai() {
  ultrasonikMulai(sensor);
}

bool deteksiTanganUpdate(unsigned long now) {
  if (now - tBaca < TANGAN_INTERVAL_MS) return adaTangan;
  tBaca = now;

  float j = ultrasonikBaca(sensor);

  // Log dibatasi supaya Serial Monitor tidak banjir
  if (now - tLog >= 250) {
    tLog = now;
    if (j > 0) LOG("Jarak Tangan: %.1f cm\n", j);
    else       LOG("Jarak Tangan: tidak ada pantulan\n");
  }

  bool dekat = (j > 0 && j <= JARAK_TANGAN_CM);
  if (dekat) {
    if (hit < 255) hit++;
  } else {
    hit = 0;
  }

  // Beberapa pembacaan berturut-turut = valid (menyaring noise)
  adaTangan = (hit >= TANGAN_HIT_VALID);
  return adaTangan;
}
