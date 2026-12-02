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
  uint32_t    t_us;     // micros() del instante de la ENTRADA (0 = lo pone la cola al enviar)
};

inline const char* eventos_nombre(TipoEvento t) {
  switch (t) {
    case TipoEvento::BOTON_CORTA:        return "BOTON_CORTA";
    case TipoEvento::ORDEN_ON:           return "ORDEN_ON";
    case TipoEvento::ORDEN_OFF:          return "ORDEN_OFF";
    case TipoEvento::ORDEN_CONMUTAR:     return "ORDEN_CONMUTAR";
    case TipoEvento::MEDICION:           return "MEDICION";
    case TipoEvento::PZEM_SIN_RESPUESTA: return "PZEM_SIN_RESPUESTA";
    case TipoEvento::NUEVA_TARIFA:       return "NUEVA_TARIFA";
    case TipoEvento::BORRAR_MEMORIA:     return "BORRAR_MEMORIA";
  }
  return "?";
}
