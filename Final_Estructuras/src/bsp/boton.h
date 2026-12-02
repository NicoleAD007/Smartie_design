#pragma once
#include <stdint.h>
// boton - pulsador local con antirrebote y detección de pulsación corta/larga.
//   CORTA: se suelta antes de 5 s  -> ON/OFF
//   LARGA: se mantiene 5 s         -> abrir portal de configuración
//          (se avisa al cumplir los 5 s, sin esperar a que se suelte)

enum class EventoBoton : uint8_t { NINGUNO, CORTA, LARGA };

void boton_init();
EventoBoton boton_update();   // llamar en CADA vuelta del loop(); devuelve el evento si ocurrió
bool boton_presionado();      // estado estable actual (ya sin rebotes)
uint32_t boton_tFlancoUs();   // micros() del primer flanco del último cambio (para medir latencias)
