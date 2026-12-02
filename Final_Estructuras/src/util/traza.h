#pragma once
#include <stdint.h>
// traza - registro con marca de tiempo en microsegundos, para medir
// cuánto tarda el sistema desde una entrada hasta una salida.
//   nivel 0: apagada (por defecto)
//   nivel 1: eventos, cola, relé y LED (sin las mediciones periódicas)
//   nivel 2: todo, incluidas las mediciones de cada segundo
// Se cambia con los comandos "traza on", "traza todo" y "traza off".
// Formato:  [T   12345678 us] texto

extern volatile uint8_t trazaNivel;
void traza(const char* fmt, ...);            // imprime si trazaNivel >= 1
void trazaDetalle(const char* fmt, ...);     // imprime si trazaNivel >= 2
