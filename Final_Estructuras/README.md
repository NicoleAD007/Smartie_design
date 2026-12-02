# Smartie – firmware (ESP32-C3)

Enchufe inteligente de 120 VAC: relé, LED RGB, pulsador, medición con PZEM-004T,
control por voz (Sinric Pro) y Bluetooth. Arduino-ESP32 sobre FreeRTOS, con PlatformIO.

## Estructura

```
include/            compartido por todas las capas
  config.h          pines, umbrales, tiempos y prioridades
  eventos.h         tipo Evento (lo que viaja por la cola)
  secrets.h         credenciales (NO se sube a GitHub; copiar de secrets.example.h)
src/
  main.cpp          setup(): inicializa y crea las tareas
  bsp/              Board Support Package: lo único que toca el hardware
    rele  leds  boton  medicion (PZEM/simulador)  almacen (NVS)
  app/              aplicación
    estados (máquina de estados)  cola  tareas (FreeRTOS)
    interfaz (botón + LED + comandos)  conectividad (Wi-Fi + Sinric)  ble
  util/
    traza           registro con tiempos en µs
```

Regla de dependencias: `app/` usa `bsp/`; `bsp/` nunca incluye nada de `app/`.
Cada módulo es un par `.h` (interfaz pública) / `.cpp` (implementación con variables `static`).

## Compilar
1. Copiar `include/secrets.example.h` a `include/secrets.h` y llenar los datos.
2. PlatformIO: Build y Upload (entorno `esp32c3`). Monitor a 115200.
3. En el monitor, `?` muestra los comandos de prueba.

## Pruebas (comandos del monitor serie)

| Comando | Qué hace |
|---|---|
| `traza on` / `todo` / `off` | Registra con tiempo en µs: entrada, cola, atención en tProteccion, GPIO4 y LED |
| `lat` | Latencias, periodo real de tInterfaz y duración de las lecturas del PZEM |
| `rafaga` | Prueba A1: cuatro eventos casi simultáneos |
| `i <A>` · `v <V>` · `modo sim` / `modo pzem` | Simulador y fuente de medición |
| `e` · `s` · `p` · `on` / `off` · `r` | Estado, tareas, diagnóstico del PZEM y control |

El protocolo completo (apartados A y B, condiciones límite y guion de la demostración)
está en [`docs/Smartie_Evidencia_firmware_SMT-EV-001.pdf`](docs/Smartie_Evidencia_firmware_SMT-EV-001.pdf).

## Tareas de FreeRTOS

| Tarea | Prioridad | Espera en | Hace |
|---|---|---|---|
| tProteccion | 3 | `xQueueReceive` (máx. 100 ms) | Máquina de estados; única que mueve el relé y escribe la NVS |
| tMedicion | 1 | `vTaskDelayUntil` (1 s) | Lee el PZEM o el simulador y envía la medición a la cola |
| tInterfaz | 1 | `vTaskDelay` (10 ms) | Pulsador con antirrebote, LED RGB y comandos |
| tConectividad | 1 | `vTaskDelay` (10 ms) | Wi-Fi + Sinric Pro y Bluetooth |
