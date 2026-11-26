#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "cola.h"
#include "config.h"

static QueueHandle_t colaEventos = nullptr;

void cola_init() {
  colaEventos = xQueueCreate(TAM_COLA_EVENTOS, sizeof(Evento));
  if (colaEventos == nullptr) {
    Serial.println("[RTOS] ERROR: no se pudo crear la cola de eventos");
  }
}

bool cola_enviar(const Evento &e) {
  if (colaEventos == nullptr) return false;
  // Tiempo de espera 0: quien envía nunca se queda bloqueado
  if (xQueueSend(colaEventos, &e, 0) != pdTRUE) {
    Serial.println("[RTOS] AVISO: cola de eventos llena, evento descartado");
    return false;
  }
  return true;
}

bool cola_recibir(Evento &e, unsigned long esperaMs) {
  if (colaEventos == nullptr) return false;
  return xQueueReceive(colaEventos, &e, pdMS_TO_TICKS(esperaMs)) == pdTRUE;
}
