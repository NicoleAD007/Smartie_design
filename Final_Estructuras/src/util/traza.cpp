#include <Arduino.h>
#include <stdarg.h>
#include "traza.h"

volatile uint8_t trazaNivel = 0;

static void imprimir(const char* fmt, va_list args) {
  char buf[160];
  uint32_t t = micros();                     // se toma ANTES de formatear el texto
  vsnprintf(buf, sizeof(buf), fmt, args);
  Serial.printf("[T %10lu us] %s\n", (unsigned long)t, buf);
}

void traza(const char* fmt, ...) {
  if (trazaNivel < 1) return;
  va_list a; va_start(a, fmt); imprimir(fmt, a); va_end(a);
}

void trazaDetalle(const char* fmt, ...) {
  if (trazaNivel < 2) return;
  va_list a; va_start(a, fmt); imprimir(fmt, a); va_end(a);
}
