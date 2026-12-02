#pragma once
// rele - control del relé que conecta o desconecta la carga.
// Regla de seguridad: el relé SIEMPRE arranca abierto (OFF).

void rele_init();          // llamar primero en setup(): deja la carga desconectada
void rele_set(bool on);    // true = carga conectada
bool rele_get();           // estado actual
