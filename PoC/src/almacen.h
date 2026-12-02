#pragma once
// almacen - memoria no volátil (NVS) con la librería Preferences del framework.
// Lo que se guarda sobrevive a cortes de luz y reinicios.
//
//   clave   | tipo  | qué guarda
//   --------+-------+-------------------------------------------
//   rele    | bool  | último estado ON/OFF pedido por el usuario
//   fallaI  | bool  | hay una falla de corriente sin rearmar
//   tarifa  | float | tarifa de energía en COP/kWh
//
// Solo escribe cuando el valor cambia, para no desgastar la flash.
// Solo la tarea tProteccion la usa (así no hay dos tareas escribiendo a la vez).

struct DatosGuardados {
  bool  rele;
  bool  fallaCorriente;
  float tarifa;
};

void           almacen_init();
DatosGuardados almacen_cargar();
DatosGuardados almacen_copia();          // últimos valores conocidos (sin leer la flash)
void almacen_guardarRele(bool on);
void almacen_guardarFallaCorriente(bool pendiente);
void almacen_guardarTarifa(float copKwh);
void almacen_borrar();                   // vuelve a los valores por defecto
