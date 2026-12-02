#pragma once
// conectividad - Wi-Fi + Sinric Pro (Google Home, SmartThings/Bixby, Alexa).
// La ejecuta la tarea tConectividad. Nunca mueve el relé: las órdenes de la
// nube se envían como eventos a la cola, y tProteccion decide.
//
// El Wi-Fi se conecta y reconecta solo. Si se cae el Wi-Fi o la nube,
// el botón, el Bluetooth y las protecciones siguen funcionando.

void conect_init();
void conect_update();                 // llamar seguido desde tConectividad
bool conect_wifiOk();                 // conectado a la red Wi-Fi
bool conect_nubeOk();                 // conectado a Sinric Pro
void conect_reportarEstado(bool on);  // pedir que se avise a la app (se puede llamar desde cualquier tarea)
void conect_imprimirInfo();
