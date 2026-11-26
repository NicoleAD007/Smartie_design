#include "rele.h"
#include "config.h"

static bool estadoRele = false;

// Traduce "on/off" al nivel eléctrico según cómo esté cableado el relé
static uint8_t nivel(bool on) {
  return (on == RELE_ACTIVO_ALTO) ? HIGH : LOW;
}

void rele_init() {
  // Se configura como salida y se pone en OFF de inmediato.
  // Mientras el ESP32 arranca, la resistencia pull-down del gate (R7 en la PCB)
  // mantiene el relé apagado, así que no hay pulso al encender.
  pinMode(PIN_RELE, OUTPUT);
  digitalWrite(PIN_RELE, nivel(false));
  estadoRele = false;
}

void rele_set(bool on) {
  digitalWrite(PIN_RELE, nivel(on));
  estadoRele = on;
}

bool rele_get() {
  return estadoRele;
}
