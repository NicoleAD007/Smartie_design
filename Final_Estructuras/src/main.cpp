// =====================================================================
//  SMARTIE - main.cpp
//  v0.7.0: etapas 0-5 + conectividad + instrumentación de pruebas
//   - Relé, LED RGB y botón (etapas 1-2)
//   - Memoria NVS: último estado, falla pendiente y tarifa (etapa 3)
//   - Máquina de estados con protección y rearme (etapa 4)
//   - FreeRTOS: 4 tareas + cola de eventos (etapa 4)
//   - Wi-Fi + Sinric Pro: Google Home, SmartThings/Bixby, Alexa (etapa 7)
//   - Bluetooth (BLE): control local sin internet
//   - PZEM real por UART1 (etapa 5); modo "sim" para probar sin 120 V
//
//  Organización por capas:
//    include/   config.h (pines, umbrales, prioridades) · eventos.h (tipo Evento)
//    src/bsp/   BSP: lo único que toca el hardware (relé, LEDs, botón, PZEM, NVS)
//    src/app/   aplicación: máquina de estados, cola, tareas, interfaz, Wi-Fi/Sinric, BLE
//    src/util/  traza con tiempos en µs
//  Regla: bsp/ nunca incluye nada de app/.
//
//  setup() solo prepara el hardware y crea las tareas.
//  Desde ahí, todo el trabajo lo hacen las tareas (ver tareas.h).
// =====================================================================
#include <Arduino.h>
#include "config.h"
#include "rele.h"
#include "leds.h"
#include "cola.h"
#include "interfaz.h"
#include "tareas.h"

void setup() {
  rele_init();                 // 1) LO PRIMERO: carga desconectada

  Serial.begin(115200);
  delay(1500);                 // da tiempo a abrir el monitor serie

  interfaz_init();             // 2) LED RGB y botón
  interfaz_imprimirConfig();
  leds_pruebaColores();        //    rojo, verde, azul

  cola_init();                 // 3) cola de eventos de FreeRTOS
  tareas_crear();              // 4) tProteccion, tMedicion, tInterfaz, tConectividad
}

void loop() {
  // El trabajo lo hacen las tareas. La tarea de Arduino (loopTask) ya no
  // se necesita, así que se elimina para liberar su memoria.
  vTaskDelete(NULL);
}
