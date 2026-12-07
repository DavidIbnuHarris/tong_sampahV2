#include "ultrasonik.h"

void ultrasonikMulai(const Ultrasonik& u) {
  pinMode(u.trig, OUTPUT);
  pinMode(u.echo, INPUT);
  digitalWrite(u.trig, LOW);
}

float ultrasonikBaca(const Ultrasonik& u) {
  digitalWrite(u.trig, LOW);
  delayMicroseconds(2);
  digitalWrite(u.trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(u.trig, LOW);

  unsigned long durasi = pulseIn(u.echo, HIGH, u.timeoutUs);
  if (durasi == 0) return JARAK_TIDAK_ADA;
  return durasi * 0.0343f / 2.0f;  // kecepatan suara ~0,0343 cm/us
}
