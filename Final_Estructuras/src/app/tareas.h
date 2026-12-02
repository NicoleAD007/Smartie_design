#pragma once
// tareas - las cuatro tareas de FreeRTOS de Smartie.
//
//  Tarea        | Prio | Periodo          | Hace
//  -------------+------+------------------+----------------------------------------
//  tProteccion  |  3   | por eventos      | máquina de estados; ÚNICA que mueve el relé
//               |      | (mín. cada 100ms)| y escribe en la NVS
//  tMedicion    |  1   | 1 s              | lee el PZEM (real o simulado) y envía la medición
//  tInterfaz    |  1   | 10 ms            | botón, LED RGB y comandos del monitor serie
//  tConectividad|  1   | 10 ms            | Wi-Fi + Sinric Pro (voz) y Bluetooth
//
//  Se comunican con la cola de eventos (cola.h).

void tareas_crear();
void tareas_imprimirInfo();   // nombre, prioridad y pila libre de cada tarea
void tareas_imprimirMetricas(); // latencias y periodos medidos (y los reinicia)
