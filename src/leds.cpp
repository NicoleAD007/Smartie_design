#include <Arduino.h>
#include "leds.h"
#include "config.h"

struct InfoLed {
  uint8_t   pin;
  PatronLed patron;
  bool      encendido;   // lo que está mostrando ahora mismo
};

static InfoLed leds[] = {
  { PIN_LED_ROJO,  PatronLed::APAGADO, false },
  { PIN_LED_VERDE, PatronLed::APAGADO, false },
  { PIN_LED_AZUL,  PatronLed::APAGADO, false },
};
constexpr uint8_t NUM_LEDS = sizeof(leds) / sizeof(leds[0]);

static void escribir(InfoLed &l, bool on) {
  if (on == l.encendido) return;               // solo escribe si cambia
  digitalWrite(l.pin, (on == LED_ACTIVO_ALTO) ? HIGH : LOW);
  l.encendido = on;
}

void leds_init() {
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    pinMode(leds[i].pin, OUTPUT);
    leds[i].encendido = true;                   // fuerza la primera escritura
    escribir(leds[i], false);
    leds[i].patron = PatronLed::APAGADO;
  }
}

void leds_set(Led led, PatronLed patron) {
  leds[(uint8_t)led].patron = patron;
}

void leds_apagarTodos() {
  for (uint8_t i = 0; i < NUM_LEDS; i++) leds[i].patron = PatronLed::APAGADO;
}

void leds_mostrar(Led led, PatronLed patron) {
  leds_apagarTodos();
  leds_set(led, patron);
}

PatronLed leds_get(Led led) {
  return leds[(uint8_t)led].patron;
}

void leds_update() {
  unsigned long t = millis();
  // Fase del parpadeo calculada con millis(): primera mitad del periodo
  // encendido, segunda mitad apagado. No bloquea nada.
  bool faseLenta  = (t % PARPADEO_LENTO_MS)  < (PARPADEO_LENTO_MS / 2);
  bool faseRapida = (t % PARPADEO_RAPIDO_MS) < (PARPADEO_RAPIDO_MS / 2);

  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    bool on = false;
    switch (leds[i].patron) {
      case PatronLed::APAGADO: on = false;      break;
      case PatronLed::FIJO:    on = true;       break;
      case PatronLed::LENTO:   on = faseLenta;  break;
      case PatronLed::RAPIDO:  on = faseRapida; break;
    }
    escribir(leds[i], on);
  }
}

void leds_pruebaColores() {
  // Única parte con delay(): corre una vez en setup(), con el relé ya en OFF.
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    escribir(leds[i], true);
    delay(PRUEBA_LED_MS);
    escribir(leds[i], false);
  }
}

const char* leds_nombrePatron(PatronLed p) {
  switch (p) {
    case PatronLed::APAGADO: return "apagado";
    case PatronLed::FIJO:    return "fijo";
    case PatronLed::LENTO:   return "parpadeo lento";
    case PatronLed::RAPIDO:  return "parpadeo rapido";
  }
  return "?";
}

const char* leds_nombreLed(Led l) {
  switch (l) {
    case Led::ROJO:  return "ROJO";
    case Led::VERDE: return "VERDE";
    case Led::AZUL:  return "AZUL";
  }
  return "?";
}
