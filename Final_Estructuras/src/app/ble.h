#pragma once
// ble - control local por Bluetooth Low Energy (librería NimBLE).
// Sirve aunque no haya Wi-Fi ni internet. Se prueba con la app gratuita
// nRF Connect o LightBlue, buscando el dispositivo "Smartie".
//
// Servicio Smartie (UUID en config.h) con dos características:
//   "rele"   (leer / escribir / notificar): escribir 1 = encender, 0 = apagar
//   "estado" (leer / notificar): texto "OPERACION;ON;120.0V;0.50A;60.0W"
//
// Igual que la app: BLE solo PIDE; tProteccion decide.

void ble_init();
void ble_update();                    // llamar seguido desde tConectividad
bool ble_conectado();
void ble_reportarEstado(bool on);     // se puede llamar desde cualquier tarea
