#pragma once
#include <stdint.h>
// leds - LED RGB de estado (D100 en la PCB), un canal por color, sin delay().
// El LED "Power_Good" (D101) va directo a 3.3 V: es hardware, el firmware no lo maneja.
//
// Como es UN solo LED RGB, se muestra un estado a la vez por prioridad
// (eso lo decide main.cpp / la máquina de estados):
//   1. Falla     -> ROJO   (fijo: corriente o PZEM | lento: tensión)
//   2. Portal    -> AZUL   parpadeo rápido
//   3. Sin Wi-Fi -> AZUL   parpadeo lento
//   4. Normal    -> VERDE  fijo si la carga está conectada, apagado si no

enum class Led : uint8_t { ROJO, VERDE, AZUL };
enum class PatronLed : uint8_t { APAGADO, FIJO, LENTO, RAPIDO };

void leds_init();
void leds_set(Led led, PatronLed patron);   // patrón de un canal
void leds_mostrar(Led led, PatronLed patron); // ese canal con ese patrón y los otros apagados
void leds_apagarTodos();
PatronLed leds_get(Led led);
void leds_update();                         // llamar en CADA vuelta del loop()
void leds_pruebaColores();                  // rojo, verde, azul al arrancar (solo en setup)

const char* leds_nombrePatron(PatronLed p);
const char* leds_nombreLed(Led l);
