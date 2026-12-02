#pragma once
#include "eventos.h"
// cola - cola de eventos de FreeRTOS que conecta las tareas con tProteccion.
//   tInterfaz  ─┐
//   tMedicion  ─┼─► [ colaEventos ] ─► tProteccion ─► relé
//   (Sinric)   ─┘

void cola_init();                                   // crear la cola (en setup)
bool cola_enviar(const Evento &e);                  // no bloquea; false si está llena
bool cola_recibir(Evento &e, unsigned long esperaMs); // espera hasta esperaMs
