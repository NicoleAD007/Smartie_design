#pragma once
// interfaz - lo que el usuario ve y toca: botón, LED RGB y monitor serie.
// La ejecuta la tarea tInterfaz cada 10 ms.

void interfaz_init();
void interfaz_actualizar();
void interfaz_imprimirConfig();
