#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "tareas.h"
#include "config.h"
#include "cola.h"
#include "estados.h"
#include "medicion.h"
#include "interfaz.h"
#include "conectividad.h"
#include "ble.h"

static TaskHandle_t hProteccion = nullptr;
static TaskHandle_t hMedicion   = nullptr;
static TaskHandle_t hInterfaz   = nullptr;
static TaskHandle_t hConectividad = nullptr;

// ---------------------------------------------------------------------
//  tProteccion: espera eventos en la cola y ejecuta la máquina de estados
// ---------------------------------------------------------------------
static void tareaProteccion(void*) {
  estados_init();                                   // carga la NVS
  Evento e;
  for (;;) {
    // Se BLOQUEA hasta que llegue un evento (máx. 100 ms). Mientras espera,
    // no consume CPU y las demás tareas pueden correr.
    if (cola_recibir(e, ESPERA_COLA_MS)) {
      estados_procesar(e);
    }
    estados_revisarTiempos();
  }
}

// ---------------------------------------------------------------------
//  tMedicion: cada 1 s lee el PZEM (simulado) y envía el resultado
// ---------------------------------------------------------------------
static void tareaMedicion(void*) {
  medicion_init();
  TickType_t ultimoDespertar = xTaskGetTickCount();
  for (;;) {
    // vTaskDelayUntil: periodo exacto de 1 s, sin acumular retrasos
    vTaskDelayUntil(&ultimoDespertar, pdMS_TO_TICKS(PERIODO_MEDICION_MS));
    Evento e = { TipoEvento::MEDICION, 0, 0, 0, "PZEM", 0, 0, 0 };
    if (!medicion_leer(e)) {
      e.tipo = TipoEvento::PZEM_SIN_RESPUESTA;
    }
    cola_enviar(e);
  }
}

// ---------------------------------------------------------------------
//  tInterfaz: botón, LED RGB y monitor serie cada 10 ms
// ---------------------------------------------------------------------
static void tareaInterfaz(void*) {
  for (;;) {
    interfaz_actualizar();
    vTaskDelay(pdMS_TO_TICKS(PERIODO_INTERFAZ_MS));  // cede la CPU 10 ms
  }
}

// ---------------------------------------------------------------------
//  tConectividad: Wi-Fi, Sinric Pro y Bluetooth
//  Si la nube tarda o se bloquea, solo se demora ESTA tarea:
//  tProteccion (prioridad 3) sigue protegiendo.
// ---------------------------------------------------------------------
static void tareaConectividad(void*) {
  conect_init();
  ble_init();
  for (;;) {
    conect_update();
    ble_update();
    vTaskDelay(pdMS_TO_TICKS(PERIODO_CONECTIVIDAD_MS));
  }
}

// ---------------------------------------------------------------------
void tareas_crear() {
  // xTaskCreate(función, nombre, pila [bytes], parámetro, prioridad, handle)
  xTaskCreate(tareaProteccion, "tProteccion", PILA_PROTECCION, nullptr, PRIO_PROTECCION, &hProteccion);
  xTaskCreate(tareaMedicion,   "tMedicion",   PILA_MEDICION,   nullptr, PRIO_MEDICION,   &hMedicion);
  xTaskCreate(tareaInterfaz,   "tInterfaz",   PILA_INTERFAZ,   nullptr, PRIO_INTERFAZ,   &hInterfaz);
  xTaskCreate(tareaConectividad, "tConectividad", PILA_CONECTIVIDAD, nullptr, PRIO_CONECTIVIDAD, &hConectividad);
}

static void infoTarea(TaskHandle_t h) {
  if (h == nullptr) return;
  Serial.printf("  %-14s prioridad %u | pila libre minima: %u bytes\n",
                pcTaskGetName(h), (unsigned)uxTaskPriorityGet(h),
                (unsigned)uxTaskGetStackHighWaterMark(h));
}

void tareas_imprimirInfo() {
  Serial.println("\n--- FreeRTOS ---");
  infoTarea(hProteccion);
  infoTarea(hMedicion);
  infoTarea(hInterfaz);
  infoTarea(hConectividad);
  Serial.printf("  Tareas activas en total: %u | memoria libre: %u bytes\n\n",
                (unsigned)uxTaskGetNumberOfTasks(), (unsigned)ESP.getFreeHeap());
}
