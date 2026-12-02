#pragma once
// =====================================================================
//  config.h - TODO lo ajustable de Smartie en un solo lugar
//  (pines, niveles activos, tiempos y umbrales)
//  Pines tomados del esquemático Smartie_Design_PCB (15/11/2026), hoja 3.
// =====================================================================
#include <Arduino.h>

#define FIRMWARE_VERSION "0.7.0 (etapas 0-5 + instrumentacion de pruebas)"

// ---------------------------------------------------------------------
//  PINES
// ---------------------------------------------------------------------
#if defined(PLACA_S3)
// --- Pruebas en la ESP32-S3 del profesor (no es la PCB) ---
constexpr uint8_t PIN_RELE          = 4;
constexpr uint8_t PIN_BOTON         = 0;     // botón BOOT de la tarjeta
constexpr bool    BOTON_ACTIVO_ALTO = false; // BOOT: presionado = LOW
constexpr uint8_t PIN_LED_ROJO      = 5;
constexpr uint8_t PIN_LED_VERDE     = 6;
constexpr uint8_t PIN_LED_AZUL      = 7;
constexpr uint8_t PIN_PZEM_RX       = 18;    // (etapa 5)
constexpr uint8_t PIN_PZEM_TX       = 17;    // (etapa 5)
constexpr const char* NOMBRE_PLACA  = "ESP32-S3 (pruebas)";
#else
// --- ESP32-C3-WROOM-02: PCB de Smartie (U100) ---
//  Pin del módulo -> GPIO -> red del esquemático
//   3  -> IO4  -> Relay       (gate de Q1 con R7 10k a GND: activo en ALTO)
//   4  -> IO5  -> RED_LED     (Q100 -> canal rojo del LED RGB D100)
//   5  -> IO6  -> GREEN_LED   (Q101 -> canal verde)
//   6  -> IO7  -> BLUE_LED    (Q102 -> canal azul)
//   10 -> IO10 -> SW_ON/OFF   (SW102 a 3.3V, R116 10k a GND, RC 1k/100nF)
//   18 -> IO0  -> UART1_RX    (viene del TX del PZEM por el divisor R104/R105)
//   17 -> IO1  -> UART1_TX    (va al RX del PZEM por R103 330R)
//   8  -> IO9  -> BOOT  | 7 -> IO8 (pull-up R101) | 16 -> IO2 (pull-up R102)  -> no usar
//   13/14 -> IO18/IO19 -> USB_D_N / USB_D_P                                    -> no usar
constexpr uint8_t PIN_RELE          = 4;
constexpr uint8_t PIN_BOTON         = 10;
constexpr bool    BOTON_ACTIVO_ALTO = true;  // presionado = HIGH (pull-down externo)
constexpr uint8_t PIN_LED_ROJO      = 5;
constexpr uint8_t PIN_LED_VERDE     = 6;
constexpr uint8_t PIN_LED_AZUL      = 7;
constexpr uint8_t PIN_PZEM_RX       = 0;     // entra al C3 (UART1_RX)   (etapa 5)
constexpr uint8_t PIN_PZEM_TX       = 1;     // sale del C3 (UART1_TX)   (etapa 5)
constexpr const char* NOMBRE_PLACA  = "ESP32-C3 (PCB Smartie)";
#endif

// ---------------------------------------------------------------------
//  NIVELES ACTIVOS
// ---------------------------------------------------------------------
// Relé: NFET Q1 -> HIGH en el gate = bobina energizada = carga conectada.
// (Si pruebas con un módulo relé "activo en bajo", cambia a false.)
constexpr bool RELE_ACTIVO_ALTO = true;
// LED RGB de ánodo común a 5 V, cada canal con su NFET: HIGH = canal encendido.
constexpr bool LED_ACTIVO_ALTO  = true;

// ---------------------------------------------------------------------
//  TIEMPOS (ms)
// ---------------------------------------------------------------------
constexpr unsigned long ANTIRREBOTE_MS      = 30;    // el RC de la PCB (0.1 ms) ya filtra algo
constexpr unsigned long PULSACION_LARGA_MS  = 5000;  // pulsación larga = abrir portal
constexpr unsigned long PARPADEO_LENTO_MS   = 1000;  // periodo completo (500 on / 500 off)
constexpr unsigned long PARPADEO_RAPIDO_MS  = 200;   // periodo completo (100 on / 100 off)
constexpr unsigned long PRUEBA_LED_MS       = 300;   // prueba de colores al arrancar

// ---------------------------------------------------------------------
//  UMBRALES DE PROTECCIÓN (se usan desde la etapa 4)
// ---------------------------------------------------------------------
constexpr float         I_MAX_A             = 9.0f;
constexpr float         V_MAX               = 135.0f;
constexpr unsigned long V_MAX_SOSTENIDO_MS  = 2000;
constexpr float         V_MIN               = 100.0f;
constexpr float         V_REARME_MIN        = 105.0f;
constexpr float         V_REARME_MAX        = 130.0f;
constexpr unsigned long REARME_TENSION_MS   = 10000;
constexpr unsigned long PERIODO_MEDICION_MS = 1000;

constexpr unsigned long TIMEOUT_MEDICION_MS = 5000;   // sin mediciones 5 s -> FALLA_PZEM
constexpr unsigned long PZEM_RECIENTE_MS    = 3000;   // "el PZEM volvió" = midió hace < 3 s
constexpr unsigned long REARME_MIN_MS       = 1000;   // un rearme manual debe llegar >= 1 s DESPUÉS
                                                      // de la falla (evita que una orden que ya
                                                      // venía en la cola rearme por accidente)

// ---------------------------------------------------------------------
//  FreeRTOS: tareas y cola de eventos (etapa 4)
// ---------------------------------------------------------------------
//  El C3 tiene UN núcleo: la prioridad decide quién corre primero.
constexpr uint8_t  PRIO_PROTECCION     = 3;      // la más alta: máquina de estados + relé
constexpr uint8_t  PRIO_MEDICION       = 1;      // lectura del PZEM
// (Prioridad 1, igual que interfaz y conectividad: cuando el PZEM no responde,
//  la librería espera ~100 ms activamente; con la misma prioridad FreeRTOS
//  reparte la CPU y el botón, el LED y el Wi-Fi no se congelan. La protección
//  sigue siendo la más alta, 3.)
constexpr uint8_t  PRIO_INTERFAZ       = 1;      // botón, LED, monitor serie
constexpr uint8_t  PRIO_CONECTIVIDAD   = 1;      // Wi-Fi, Sinric Pro y Bluetooth
constexpr uint32_t PILA_PROTECCION     = 4096;   // bytes de pila de cada tarea
constexpr uint32_t PILA_MEDICION       = 3072;
constexpr uint32_t PILA_INTERFAZ       = 4096;
constexpr uint32_t PILA_CONECTIVIDAD   = 8192;   // Sinric usa JSON: necesita más pila
constexpr unsigned long PERIODO_INTERFAZ_MS = 10;
constexpr unsigned long ESPERA_COLA_MS      = 100; // tProteccion revisa tiempos al menos cada 100 ms
constexpr uint8_t  TAM_COLA_EVENTOS    = 16;

// ---------------------------------------------------------------------
//  CONECTIVIDAD
// ---------------------------------------------------------------------
#define HABILITAR_SINRIC  1   // Wi-Fi + Sinric Pro (Google Home, SmartThings/Bixby, Alexa)
#define HABILITAR_BLE     1   // control local por Bluetooth (app nRF Connect / LightBlue)
constexpr unsigned long PERIODO_CONECTIVIDAD_MS = 10;
constexpr unsigned long PERIODO_BLE_ESTADO_MS   = 1000;  // actualiza la característica "estado"
constexpr const char* NOMBRE_BLE      = "Smartie";
// UUID propios del servicio Bluetooth de Smartie
constexpr const char* BLE_UUID_SERVICIO = "6f3a0001-5a2b-4c1d-9e8f-536d61727469";
constexpr const char* BLE_UUID_RELE     = "6f3a0002-5a2b-4c1d-9e8f-536d61727469"; // leer/escribir "1"/"0"
constexpr const char* BLE_UUID_ESTADO   = "6f3a0003-5a2b-4c1d-9e8f-536d61727469"; // leer/notificar texto

// Fuente de mediciones al arrancar (etapa 5):
//   ModoMedicion::SIMULADO -> la protección usa el simulador (pruebas sin 120 V)
//   ModoMedicion::PZEM     -> la protección usa el PZEM real (producto final)
// Se cambia en marcha con los comandos "modo sim" / "modo pzem".
#define MODO_MEDICION_INICIAL ModoMedicion::SIMULADO

// ---------------------------------------------------------------------
//  ENERGÍA (etapa 6)
// ---------------------------------------------------------------------
constexpr float TARIFA_DEFECTO_COP_KWH = 850.0f;
