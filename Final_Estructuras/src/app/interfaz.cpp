#include <Arduino.h>
#include <stdlib.h>
#include <string.h>
#include "interfaz.h"
#include "config.h"
#include "rele.h"
#include "leds.h"
#include "boton.h"
#include "cola.h"
#include "estados.h"
#include "medicion.h"
#include "almacen.h"
#include "tareas.h"
#include "conectividad.h"
#include "ble.h"
#include "traza.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// Portal simulado hasta la etapa 8
static bool modoPortal = false;

// ---------------------------------------------------------------------
//  LED RGB: un estado a la vez, por prioridad
// ---------------------------------------------------------------------
// Prioridad (v0.7.0): el estado de la CARGA va antes que el de la conectividad,
// porque es lo más importante para el usuario y así se ve aunque no haya Wi-Fi.
static void actualizarIndicador() {
  static int ultimoCodigo = -1;
  Estado e = estados_get();
  Led led = Led::VERDE; PatronLed pat = PatronLed::APAGADO; const char* desc = "apagado";

  if (e == Estado::FALLA_TENSION)                                  { led = Led::ROJO;  pat = PatronLed::LENTO;  desc = "ROJO lento (falla de tension)"; }
  else if (e == Estado::FALLA_CORRIENTE || e == Estado::FALLA_PZEM) { led = Led::ROJO;  pat = PatronLed::FIJO;   desc = "ROJO fijo (falla, rearme manual)"; }
  else if (modoPortal)                                             { led = Led::AZUL;  pat = PatronLed::RAPIDO; desc = "AZUL rapido (configuracion)"; }
  else if (e == Estado::INICIO)                                    { led = Led::VERDE; pat = PatronLed::LENTO;  desc = "VERDE lento (iniciando)"; }
  else if (rele_get())                                             { led = Led::VERDE; pat = PatronLed::FIJO;   desc = "VERDE fijo (carga conectada)"; }
  else if (!conect_nubeOk())                                       { led = Led::AZUL;  pat = PatronLed::LENTO;  desc = "AZUL lento (sin nube, carga OFF)"; }

  if (pat == PatronLed::APAGADO) leds_apagarTodos();
  else                           leds_mostrar(led, pat);

  int codigo = (int)led * 10 + (int)pat;
  if (codigo != ultimoCodigo) {
    ultimoCodigo = codigo;
    uint32_t ahora = micros();
    uint32_t dtRele = ahora - estados_tCambioReleUs();
    if (dtRele < 1000000UL && estados_tEntradaCambioUs() != 0) {
      traza("SALIDA: LED RGB -> %s | rele -> LED: %lu us | entrada -> LED: %lu us", desc,
            (unsigned long)dtRele, (unsigned long)(ahora - estados_tEntradaCambioUs()));
    } else {
      traza("SALIDA: LED RGB -> %s", desc);
    }
  }
}

// ---------------------------------------------------------------------
//  Monitor serie: comandos de prueba (escribir y pulsar Enter)
// ---------------------------------------------------------------------
void interfaz_imprimirConfig() {
  Serial.println();
  Serial.println("==============================================");
  Serial.printf ("  SMARTIE  firmware %s\n", FIRMWARE_VERSION);
  Serial.printf ("  Placa: %s\n", NOMBRE_PLACA);
  Serial.println("==============================================");
  Serial.printf ("  Rele   : GPIO%-2u (activo en %s)\n", PIN_RELE, RELE_ACTIVO_ALTO ? "ALTO" : "BAJO");
  Serial.printf ("  Boton  : GPIO%-2u (activo en %s)\n", PIN_BOTON, BOTON_ACTIVO_ALTO ? "ALTO" : "BAJO");
  Serial.printf ("  LED RGB: R GPIO%u | G GPIO%u | B GPIO%u\n", PIN_LED_ROJO, PIN_LED_VERDE, PIN_LED_AZUL);
  Serial.printf ("  Umbrales: I > %.1f A | V < %.0f V | V > %.0f V (%lu s) | rearme %.0f-%.0f V (%lu s)\n",
                 I_MAX_A, V_MIN, V_MAX, V_MAX_SOSTENIDO_MS / 1000,
                 V_REARME_MIN, V_REARME_MAX, REARME_TENSION_MS / 1000);
  Serial.println("  Escribe ? y Enter para ver los comandos.");
  Serial.println("==============================================");
}

static void imprimirAyuda() {
  Serial.println("\n--- Comandos (escribe y pulsa Enter) ---");
  Serial.println("  Estado y diagnostico");
  Serial.println("    e          estado completo");
  Serial.println("    p          lectura del PZEM REAL y estadisticas");
  Serial.println("    s          tareas de FreeRTOS y uso de pila");
  Serial.println("  Pruebas y mediciones (v0.7.0)");
  Serial.println("    traza on   registra con tiempo en us: entrada, cola, tareas, rele y LED");
  Serial.println("    traza todo igual, incluyendo las mediciones de cada segundo");
  Serial.println("    traza off  apaga el registro");
  Serial.println("    lat        latencias, periodo real de tInterfaz y duracion de lecturas (y reinicia)");
  Serial.println("    rafaga     prueba de 4 eventos simultaneos (requiere OPERACION y rele OFF)");
  Serial.println("  Control");
  Serial.println("    r          conmutar rele (como el boton)");
  Serial.println("    on / off   encender / apagar (como la app)");
  Serial.println("  Medicion");
  Serial.printf ("    modo sim   la proteccion usa el SIMULADO%s\n",
                 medicion_getModo() == ModoMedicion::SIMULADO ? "  <- actual" : "");
  Serial.printf ("    modo pzem  la proteccion usa el PZEM REAL (solo con 120 V)%s\n",
                 medicion_getModo() == ModoMedicion::PZEM ? "  <- actual" : "");
  Serial.println("  Simulador (solo en modo sim)");
  Serial.println("    v 140      voltaje simulado [V]");
  Serial.println("    i 10       corriente simulada [A] (solo circula con el rele ON)");
  Serial.println("    x          simulador deja de responder / vuelve");
  Serial.println("  Memoria");
  Serial.println("    t 900      tarifa [COP/kWh] (se guarda en la NVS)");
  Serial.println("    borrar     borrar la NVS");
  Serial.println("    ?          esta ayuda\n");
}

static void imprimirPzem() {
  DiagnosticoPzem d = medicion_diagnostico();
  Serial.println("\n--- PZEM real (UART1) ---");
  Serial.printf("  Pines: RX GPIO%u | TX GPIO%u | modo actual: %s\n",
                PIN_PZEM_RX, PIN_PZEM_TX, medicion_nombreModo(medicion_getModo()));
  Serial.printf("  Responde: %s | lecturas OK: %lu | fallidas: %lu\n", d.responde ? "SI" : "NO",
                (unsigned long)d.lecturasOk, (unsigned long)d.lecturasFallidas);
  if (d.lecturasOk > 0) {
    Serial.printf("  Ultima lectura valida (hace %lu s): %.1f V | %.3f A | %.1f W\n",
                  (millis() - d.tUltimaOk) / 1000, d.v, d.i, d.p);
    Serial.printf("                                     %.3f kWh | FP %.2f | %.1f Hz\n",
                  d.energia, d.fp, d.frec);
  } else {
    Serial.println("  Nunca ha respondido. Sin 120 V es NORMAL: su chip se alimenta de la red.");
    Serial.println("  Con 120 V, revisa: 5V y GND, RX<-GPIO1 (330 ohm), TX->divisor->GPIO0.");
  }
  Serial.println();
}

static void imprimirEstado() {
  Medicion m = estados_ultimaMedicion();
  DatosGuardados d = almacen_copia();
  Serial.println("\n--- Estado ---");
  Serial.printf("  Maquina de estados: %s\n", estados_nombre(estados_get()));
  Serial.printf("  Rele: %s | Boton: %s\n", rele_get() ? "ON" : "OFF",
                boton_presionado() ? "presionado" : "suelto");
  Serial.printf("  Fuente de medicion: %s\n",
                medicion_getModo() == ModoMedicion::PZEM ? "PZEM REAL" : "SIMULADOR");
  if (m.valida) {
    Serial.printf("  Ultima medicion: %.1f V | %.2f A | %.1f W (hace %lu ms)\n",
                  m.v, m.i, m.p, millis() - m.t);
    Serial.printf("  Energia: %.4f kWh | Costo: %.1f COP (tarifa %.1f COP/kWh)\n",
                  m.energia, m.energia * estados_tarifa(), estados_tarifa());
  } else {
    Serial.println("  Ultima medicion: ninguna");
  }
  Serial.printf("  Simulador: V=%.1f | I=%.2f | %s\n", medicion_simV(), medicion_simI(),
                medicion_simMudo() ? "MUDO" : "responde");
  Serial.printf("  PZEM real: %s\n", medicion_diagnostico().responde ? "responde" : "NO responde");
  conect_imprimirInfo();
  Serial.printf("  Bluetooth: %s | Portal(sim): %s\n",
                ble_conectado() ? "celular conectado" : "anunciando (sin conexion)",
                modoPortal ? "ABIERTO" : "cerrado");
  Serial.printf("  NVS: rele=%s | fallaI=%s | tarifa=%.1f COP/kWh\n\n",
                d.rele ? "ON" : "OFF", d.fallaCorriente ? "SI" : "NO", d.tarifa);
}

static void enviar(TipoEvento tipo, const char* origen, float v = 0) {
  Evento e = { tipo, v, 0, 0, origen, 0, 0, 0, 0 };
  cola_enviar(e);
}

// ---------------------------------------------------------------------
//  Prueba de eventos simultáneos: 4 eventos de 4 "orígenes" en < 1 ms.
//  tInterfaz sube TEMPORALMENTE su prioridad por encima de tProteccion
//  para que nadie la interrumpa mientras los mete en la cola; al bajarla,
//  tProteccion (prio 3) despierta y los atiende EN ORDEN.
//  Esperado (partiendo de OPERACION con el relé en OFF, modo sim):
//    1) BOTON_CORTA        -> relé ON
//    2) ORDEN_ON (app)     -> sin cambio (ya estaba ON)
//    3) MEDICION 12 A      -> FALLA_CORRIENTE, relé OFF
//    4) ORDEN_ON (BLE)     -> rearme IGNORADO (< 1 s después de la falla)
// ---------------------------------------------------------------------
static void pruebaRafaga() {
  if (estados_get() != Estado::OPERACION || rele_get()) {
    Serial.println("[Prueba] la rafaga necesita OPERACION con el rele en OFF (usa \"off\" o rearma primero)");
    return;
  }
  uint8_t nivelAntes = trazaNivel;
  Serial.println("\n[Prueba] RAFAGA: 4 eventos casi simultaneos (boton, app, medicion 12 A, bluetooth)");
  UBaseType_t prioAntes = uxTaskPriorityGet(NULL);
  vTaskPrioritySet(NULL, PRIO_PROTECCION + 1);       // nadie interrumpe mientras se encola
  trazaNivel = 0;                                    // sin imprimir mientras se encola (imprimir tarda ms)
  uint32_t t0 = micros();
  Evento e1 = { TipoEvento::BOTON_CORTA, 0, 0, 0, "prueba:boton", 0, 0, 0, 0 };
  Evento e2 = { TipoEvento::ORDEN_ON,    0, 0, 0, "prueba:app", 0, 0, 0, 0 };
  Evento e3 = { TipoEvento::MEDICION, 120.0f, 12.0f, 1440.0f, "prueba:medicion 12 A", 0, 1.0f, 60.0f, 0 };
  Evento e4 = { TipoEvento::ORDEN_ON,    0, 0, 0, "prueba:bluetooth", 0, 0, 0, 0 };
  cola_enviar(e1); cola_enviar(e2); cola_enviar(e3); cola_enviar(e4);
  uint32_t t1 = micros();
  trazaNivel = 1;                                     // traza ON para ver cómo tProteccion los atiende
  Serial.printf("[Prueba] 4 eventos encolados en %lu us (t=%lu us)\n", (unsigned long)(t1 - t0), (unsigned long)t0);
  vTaskPrioritySet(NULL, prioAntes);                  // aquí tProteccion toma la CPU
  Serial.printf("[Prueba] Resultado: estado=%s | rele=%s (esperado: FALLA_CORRIENTE, OFF)\n",
                estados_nombre(estados_get()), rele_get() ? "ON" : "OFF");
  Serial.println("[Prueba] Para rearmar: espera > 1 s y presiona el boton (o escribe r).\n");
  trazaNivel = nivelAntes;
}

static void procesarComando(char* linea) {
  // quitar espacios al inicio
  while (*linea == ' ') linea++;
  if (*linea == '\0') return;

  // separar comando y argumento (ej: "v 140", "modo pzem")
  char* arg = strchr(linea, ' ');
  float valor = 0;
  bool hayValor = false;
  if (arg) {
    *arg = '\0'; arg++;
    while (*arg == ' ') arg++;
    valor = atof(arg);
    hayValor = (*arg != '\0');
  }

  if      (!strcmp(linea, "?"))      imprimirAyuda();
  else if (!strcmp(linea, "e"))      imprimirEstado();
  else if (!strcmp(linea, "r"))      enviar(TipoEvento::ORDEN_CONMUTAR, "serie");
  else if (!strcmp(linea, "on"))     enviar(TipoEvento::ORDEN_ON, "app (simulada)");
  else if (!strcmp(linea, "off"))    enviar(TipoEvento::ORDEN_OFF, "app (simulada)");
  else if (!strcmp(linea, "s"))      tareas_imprimirInfo();
  else if (!strcmp(linea, "lat"))    tareas_imprimirMetricas();
  else if (!strcmp(linea, "rafaga")) pruebaRafaga();
  else if (!strcmp(linea, "traza") && hayValor) {
    if      (!strcmp(arg, "on"))   trazaNivel = 1;
    else if (!strcmp(arg, "todo")) trazaNivel = 2;
    else                           trazaNivel = 0;
    Serial.printf("[Traza] nivel %u (%s)\n", trazaNivel,
                  trazaNivel == 0 ? "apagada" : trazaNivel == 1 ? "eventos, rele y LED" : "todo");
  }
  else if (!strcmp(linea, "p"))      imprimirPzem();
  else if (!strcmp(linea, "modo") && hayValor && !strcmp(arg, "pzem")) {
    medicion_setModo(ModoMedicion::PZEM);
    if (!medicion_diagnostico().responde) {
      Serial.println("[Medicion] AVISO: el PZEM no esta respondiendo: en ~1 s entrara en FALLA_PZEM.");
      Serial.println("           Para volver: \"modo sim\" y luego el boton (rearme manual).");
    }
  }
  else if (!strcmp(linea, "modo") && hayValor && !strcmp(arg, "sim")) {
    medicion_setModo(ModoMedicion::SIMULADO);
  }
  else if (!strcmp(linea, "borrar")) enviar(TipoEvento::BORRAR_MEMORIA, "serie");
  else if (!strcmp(linea, "x")) {
    bool mudo = medicion_alternarMudo();
    Serial.printf("[Sim] simulador %s\n", mudo ? "MUDO (no responde)" : "responde otra vez");
  }
  else if (!strcmp(linea, "v") && hayValor) {
    medicion_simularVoltaje(valor);
    Serial.printf("[Sim] voltaje = %.1f V\n", valor);
  }
  else if (!strcmp(linea, "i") && hayValor) {
    medicion_simularCorriente(valor);
    Serial.printf("[Sim] corriente de la carga = %.2f A\n", valor);
  }
  else if (!strcmp(linea, "t") && hayValor && valor > 0) {
    enviar(TipoEvento::NUEVA_TARIFA, "serie", valor);
  }
  else {
    Serial.printf("Comando no reconocido: \"%s\". Escribe ? para ver la ayuda.\n", linea);
  }
}

static void atenderSerial() {
  static char linea[32];
  static uint8_t n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (n > 0) { linea[n] = '\0'; procesarComando(linea); n = 0; }
    } else if (n < sizeof(linea) - 1) {
      linea[n++] = c;
    }
  }
}

// ---------------------------------------------------------------------
void interfaz_init() {
  leds_init();
  boton_init();
}

void interfaz_actualizar() {
  switch (boton_update()) {
    case EventoBoton::CORTA: {
      uint32_t tFlanco = boton_tFlancoUs();
      traza("ENTRADA: GPIO%u pulsacion CORTA confirmada | flanco -> confirmacion: %lu us (antirrebote)",
            PIN_BOTON, (unsigned long)(micros() - tFlanco));
      Serial.println("[Boton] pulsacion CORTA");
      Evento e = { TipoEvento::BOTON_CORTA, 0, 0, 0, "boton", 0, 0, 0, tFlanco };  // la entrada es el flanco
      cola_enviar(e);
      break;
    }
    case EventoBoton::LARGA:
      Serial.println("[Boton] pulsacion LARGA (5 s)");
      modoPortal = !modoPortal;
      Serial.printf("[Portal] %s (simulado)\n", modoPortal ? "ABIERTO" : "CERRADO");
      break;
    case EventoBoton::NINGUNO:
      break;
  }
  atenderSerial();
  actualizarIndicador();
  leds_update();
}
