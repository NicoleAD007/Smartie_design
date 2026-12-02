#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <string.h>
#include "tareas.h"
#include "config.h"
#include "cola.h"
#include "estados.h"
#include "medicion.h"
#include "interfaz.h"
#include "conectividad.h"
#include "ble.h"
#include "traza.h"

static TaskHandle_t hProteccion = nullptr;
static TaskHandle_t hMedicion   = nullptr;
static TaskHandle_t hInterfaz   = nullptr;
static TaskHandle_t hConectividad = nullptr;

// ---------------------------------------------------------------------
//  Métricas de tiempo real (se ven y se reinician con el comando "lat")
// ---------------------------------------------------------------------
struct Estadistica { uint32_t n, suma, max; };
static Estadistica latOrden  = {0, 0, 0};  // entrada -> tProteccion la atiende (órdenes)
static Estadistica latMed    = {0, 0, 0};  // medición lista -> tProteccion la atiende
static Estadistica procProt  = {0, 0, 0};  // tiempo de procesamiento en tProteccion
static Estadistica perInterf = {0, 0, 0};  // periodo real de tInterfaz (ideal 10 ms)
static Estadistica durMed    = {0, 0, 0};  // duración de una lectura en tMedicion
static volatile uint32_t interfLentos = 0;          // periodos de tInterfaz > 20 ms

static void registrar(Estadistica &s, uint32_t v) {
  s.n++; s.suma += v; if (v > s.max) s.max = v;
}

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
      uint32_t t0 = micros();
      uint32_t espera = t0 - e.t_us;                // tiempo desde la entrada hasta ser atendido
      bool periodica = (e.tipo == TipoEvento::MEDICION || e.tipo == TipoEvento::PZEM_SIN_RESPUESTA)
                       && strncmp(e.origen, "prueba", 6) != 0;
      if (periodica) {
        registrar(latMed, espera);
        trazaDetalle("tProteccion <- %s (%s) | entrada -> atencion: %lu us",
                     eventos_nombre(e.tipo), e.origen, (unsigned long)espera);
      } else {
        registrar(latOrden, espera);
        traza("tProteccion <- %s (%s) | entrada -> atencion: %lu us",
              eventos_nombre(e.tipo), e.origen, (unsigned long)espera);
      }
      estados_procesar(e);
      registrar(procProt, micros() - t0);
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
    Evento e = { TipoEvento::MEDICION, 0, 0, 0, "PZEM", 0, 0, 0, 0 };
    uint32_t t0 = micros();
    bool ok = medicion_leer(e);
    registrar(durMed, micros() - t0);
    if (!ok) {
      e.tipo = TipoEvento::PZEM_SIN_RESPUESTA;
    }
    cola_enviar(e);
  }
}

// ---------------------------------------------------------------------
//  tInterfaz: botón, LED RGB y monitor serie cada 10 ms
// ---------------------------------------------------------------------
static void tareaInterfaz(void*) {
  uint32_t tPrev = micros();
  for (;;) {
    uint32_t t = micros();
    uint32_t periodo = t - tPrev;                   // cuánto pasó desde la vuelta anterior
    tPrev = t;
    registrar(perInterf, periodo);
    if (periodo > 20000) interfLentos++;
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

static void lineaEst(const char* nombre, Estadistica &s, const char* unidad, float div) {
  if (s.n == 0) { Serial.printf("  %-34s sin datos\n", nombre); return; }
  Serial.printf("  %-34s n=%-6lu promedio=%9.1f %s  maximo=%9.1f %s\n", nombre,
                (unsigned long)s.n, (s.suma / (float)s.n) / div, unidad, s.max / div, unidad);
}

void tareas_imprimirMetricas() {
  Serial.println("\n--- Metricas de tiempo real (desde el ultimo \"lat\") ---");
  lineaEst("Orden: entrada -> tProteccion",  latOrden,  "us", 1.0f);
  lineaEst("Medicion: lista -> tProteccion", latMed,    "us", 1.0f);
  lineaEst("Procesamiento en tProteccion",   procProt,  "us", 1.0f);
  lineaEst("Periodo real de tInterfaz",      perInterf, "ms", 1000.0f);
  Serial.printf("  %-34s %lu (de %lu)\n", "Periodos de tInterfaz > 20 ms", (unsigned long)interfLentos,
                (unsigned long)perInterf.n);
  lineaEst("Duracion de una lectura (tMedicion)", durMed, "ms", 1000.0f);
  Serial.printf("  Prioridades: tProteccion=%u tMedicion=%u tInterfaz=%u tConectividad=%u\n\n",
                PRIO_PROTECCION, PRIO_MEDICION, PRIO_INTERFAZ, PRIO_CONECTIVIDAD);
  // reiniciar
  latOrden = {0, 0, 0}; latMed = {0, 0, 0}; procProt = {0, 0, 0};
  perInterf = {0, 0, 0}; durMed = {0, 0, 0}; interfLentos = 0;
}
