#pragma once
#include <stdint.h>
#include "eventos.h"
// medicion - de dónde salen V, I, P y energía (etapa 5).
//
// Hay DOS fuentes y un MODO que elige cuál usa la protección:
//   - PZEM real   : se lee SIEMPRE cada 1 s por la UART1 (diagnóstico).
//   - Simulador   : valores que pones tú con los comandos v, i, x.
//
//   modo sim  -> la protección usa el SIMULADOR. El PZEM real se lee igual
//               y se informa ([PZEM] ...), pero si no responde NO hay falla.
//               Sirve para probar todo sin la red de 120 V.
//   modo pzem -> la protección usa el PZEM REAL. Si no responde -> FALLA_PZEM.
//               Es el modo del producto final (pruebas con 120 V supervisadas).

enum class ModoMedicion : uint8_t { SIMULADO, PZEM };

struct DiagnosticoPzem {
  bool          responde;      // la última lectura fue válida
  float         v, i, p, energia, fp, frec;
  uint32_t      lecturasOk;
  uint32_t      lecturasFallidas;
  unsigned long tUltimaOk;     // millis() de la última lectura válida
};

void  medicion_init();
bool  medicion_leer(Evento &e);       // false = la fuente elegida no respondió

void         medicion_setModo(ModoMedicion m);
ModoMedicion medicion_getModo();
const char*  medicion_nombreModo(ModoMedicion m);
DiagnosticoPzem medicion_diagnostico();

// Simulador
void  medicion_simularVoltaje(float v);
void  medicion_simularCorriente(float i);
bool  medicion_alternarMudo();        // devuelve el nuevo estado (true = mudo)
float medicion_simV();
float medicion_simI();
bool  medicion_simMudo();
