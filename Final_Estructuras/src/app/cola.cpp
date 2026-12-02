#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "cola.h"
#include "config.h"
#include "traza.h"
#include <string.h>

static QueueHandle_t colaEventos = nullptr;

void cola_init() {
  colaEventos = xQueueCreate(TAM_COLA_EVENTOS, sizeof(Evento));
  if (colaEventos == nullptr) {
    Serial.println("[RTOS] ERROR: no se pudo crear la cola de eventos");
  }
}

bool cola_enviar(const Evento &e) {
  if (colaEventos == nullptr) return false;
  Evento copia = e;
  if (copia.t_us == 0) copia.t_us = micros();      // instante de la entrada
  bool periodica = (copia.tipo == TipoEvento::MEDICION || copia.tipo == TipoEvento::PZEM_SIN_RESPUESTA)
                   && strncmp(copia.origen, "prueba", 6) != 0;
  if (periodica) trazaDetalle("cola <- %s (%s)", eventos_nombre(copia.tipo), copia.origen);
  else           traza("cola <- %s (%s) | en cola: %u", eventos_nombre(copia.tipo), copia.origen,
                       (unsigned)uxQueueMessagesWaiting(colaEventos));
  // Tiempo de espera 0: quien envía nunca se queda bloqueado
  if (xQueueSend(colaEventos, &copia, 0) != pdTRUE) {
    Serial.println("[RTOS] AVISO: cola de eventos llena, evento descartado");
    return false;
  }
  return true;
}

bool cola_recibir(Evento &e, unsigned long esperaMs) {
  if (colaEventos == nullptr) return false;
  return xQueueReceive(colaEventos, &e, pdMS_TO_TICKS(esperaMs)) == pdTRUE;
}
