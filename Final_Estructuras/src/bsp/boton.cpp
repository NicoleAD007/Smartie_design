#include <Arduino.h>
#include "boton.h"
#include "config.h"

static bool ultimaLectura = false;   // última lectura cruda (puede tener rebotes)
static bool estable       = false;   // estado ya filtrado: true = presionado
static unsigned long tCambio  = 0;   // cuándo cambió la lectura cruda
static unsigned long tPresion = 0;   // cuándo empezó la pulsación actual
static bool largaEmitida  = false;   // ya se avisó la pulsación larga de esta pulsación
static bool hayFlanco     = false;   // ya se vio el primer flanco del cambio en curso
static uint32_t tFlancoUs = 0;       // micros() del PRIMER flanco del último cambio aceptado

// Lee el pin y lo traduce a "presionado / no presionado"
static bool leerPresionado() {
  bool nivelAlto = (digitalRead(PIN_BOTON) == HIGH);
  return BOTON_ACTIVO_ALTO ? nivelAlto : !nivelAlto;
}

void boton_init() {
  // Activo en alto -> pull-down (suelto = LOW). Activo en bajo -> pull-up.
  pinMode(PIN_BOTON, BOTON_ACTIVO_ALTO ? INPUT_PULLDOWN : INPUT_PULLUP);
  ultimaLectura = estable = leerPresionado();
  tCambio = millis();
  // Si el botón ya estaba presionado al arrancar, se ignora esa pulsación.
  largaEmitida = estable;
}

EventoBoton boton_update() {
  unsigned long ahora = millis();
  bool lectura = leerPresionado();

  // 1) Si la lectura cruda cambió, reinicia el cronómetro del antirrebote
  if (lectura != ultimaLectura) {
    ultimaLectura = lectura;
    tCambio = ahora;
    if (!hayFlanco && lectura != estable) {   // primer flanco: aquí empieza la "entrada"
      hayFlanco = true;
      tFlancoUs = micros();
    }
  } else if ((ahora - tCambio) >= ANTIRREBOTE_MS && lectura == estable) {
    hayFlanco = false;                        // fue solo ruido: volvió al estado anterior
  }

  // 2) Si la lectura lleva ANTIRREBOTE_MS sin cambiar, se acepta como estable
  if ((ahora - tCambio) >= ANTIRREBOTE_MS && lectura != estable) {
    estable = lectura;
    hayFlanco = false;
    if (estable) {                    // se acaba de presionar
      tPresion = ahora;
      largaEmitida = false;
    } else {                          // se acaba de soltar
      if (!largaEmitida) return EventoBoton::CORTA;
      // si ya fue larga, soltar no genera otro evento
    }
  }

  // 3) Mientras siga presionado, ¿ya se cumplieron los 5 s?
  if (estable && !largaEmitida && (ahora - tPresion) >= PULSACION_LARGA_MS) {
    largaEmitida = true;
    return EventoBoton::LARGA;
  }

  return EventoBoton::NINGUNO;
}

bool boton_presionado() {
  return estable;
}

uint32_t boton_tFlancoUs() {
  return tFlancoUs;
}
