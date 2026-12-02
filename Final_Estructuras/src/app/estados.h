#pragma once
#include <stdint.h>
#include "eventos.h"
// estados - MÁQUINA DE ESTADOS de Smartie (control + protección).
// Es lo único que mueve el relé. La ejecuta la tarea tProteccion.
//
//  Estado           | Entra cuando                         | Sale cuando
//  -----------------+--------------------------------------+------------------------------------------
//  INICIO           | arranque                             | 1ª medición válida -> OPERACION
//                   |                                      | (restaura el último estado guardado)
//  OPERACION        | normal                               | se detecta una falla
//  FALLA_CORRIENTE  | I > 9 A                              | MANUAL (botón / orden) -> OPERACION en OFF
//                   | (se guarda en NVS: sobrevive reinicios)
//  FALLA_TENSION    | V < 100 V, o V > 135 V durante 2 s   | AUTOMÁTICO: 10 s seguidos entre 105 y 130 V
//                   |                                      | -> OPERACION con el estado que tenía antes
//  FALLA_PZEM       | el PZEM no responde (o 5 s sin datos)| MANUAL, y solo si el PZEM ya volvió a medir
//                   |                                      | -> OPERACION en OFF
//  En TODAS las fallas el relé se abre y no se deja encender.

enum class Estado : uint8_t { INICIO, OPERACION, FALLA_CORRIENTE, FALLA_TENSION, FALLA_PZEM };

struct Medicion {
  float v, i, p;
  float energia, fp, frecuencia;
  bool  valida;          // ya llegó al menos una medición
  unsigned long t;       // millis() de la última medición
};

void        estados_init();                       // carga la NVS y deja todo listo
void        estados_procesar(const Evento &e);    // atiende un evento de la cola
void        estados_revisarTiempos();             // tiempos y timeouts (llamar seguido)
Estado      estados_get();
const char* estados_nombre(Estado e);
Medicion    estados_ultimaMedicion();
float       estados_tarifa();
uint32_t    estados_tCambioReleUs();     // micros() del último cambio del relé
uint32_t    estados_tEntradaCambioUs();  // micros() de la entrada que causó ese cambio
