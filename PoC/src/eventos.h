#pragma once
#include <stdint.h>
// eventos - los "mensajes" que las tareas le envían a tProteccion por la cola.
// Nadie mueve el relé directamente: todos piden, y la máquina de estados decide.

enum class TipoEvento : uint8_t {
  BOTON_CORTA,         // pulsación corta del botón físico
  ORDEN_ON,            // orden de encender (app / voz / monitor serie)
  ORDEN_OFF,           // orden de apagar
  ORDEN_CONMUTAR,      // cambiar al estado contrario
  MEDICION,            // nueva lectura válida del PZEM (v, i, p)
  PZEM_SIN_RESPUESTA,  // el PZEM no contestó
  NUEVA_TARIFA,        // nueva tarifa en COP/kWh (en el campo v)
  BORRAR_MEMORIA       // borrar la NVS (pruebas)
};

struct Evento {
  TipoEvento  tipo;
  float       v;        // voltaje [V]  (o tarifa en NUEVA_TARIFA)
  float       i;        // corriente [A]
  float       p;        // potencia [W]
  const char* origen;   // quién lo envió: "boton", "serie", "app"...
  float       energia;  // energía acumulada [kWh]   (solo en MEDICION)
  float       fp;       // factor de potencia        (solo en MEDICION)
  float       frecuencia; // [Hz]                    (solo en MEDICION)
};
