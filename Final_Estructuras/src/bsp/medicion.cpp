#include <Arduino.h>
#include <math.h>
#include <PZEM004Tv30.h>
#include "medicion.h"
#include "config.h"
#include "rele.h"

// ---------------------------------------------------------------------
//  PZEM real en la UART1 (RX = PIN_PZEM_RX, TX = PIN_PZEM_TX, 9600 8N1)
// ---------------------------------------------------------------------
// Se crea en medicion_init() (no como variable global) para que la UART1
// se configure cuando el sistema ya arrancó.
static PZEM004Tv30* pzem = nullptr;
static DiagnosticoPzem diag = { false, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static bool respondiaAntes = false;
static volatile ModoMedicion modo = MODO_MEDICION_INICIAL;

// ---------------------------------------------------------------------
//  Simulador (lo cambia tInterfaz y lo lee tMedicion)
// ---------------------------------------------------------------------
static volatile float simV    = 120.0f;
static volatile float simI    = 0.50f;
static volatile bool  simMudo = false;
static float simEnergia = 0.0f;              // kWh acumulados por el simulador

void medicion_init() {
  pzem = new PZEM004Tv30(Serial1, PIN_PZEM_RX, PIN_PZEM_TX);
  Serial.printf("[PZEM] UART1 lista: RX GPIO%u | TX GPIO%u | 9600 bps | modo %s\n",
                PIN_PZEM_RX, PIN_PZEM_TX, medicion_nombreModo(modo));
}

// Lee el PZEM real. Si no contesta, la librería espera ~100 ms y devuelve NAN.
static bool leerPzemReal() {
  float v = pzem->voltage();               // esta llamada es la que habla con el PZEM
  if (isnan(v)) {
    diag.responde = false;
    diag.lecturasFallidas++;
  } else {
    // Las demás vienen de la misma respuesta (la librería las guarda 200 ms)
    diag.v       = v;
    diag.i       = pzem->current();
    diag.p       = pzem->power();
    diag.energia = pzem->energy();
    diag.fp      = pzem->pf();
    diag.frec    = pzem->frequency();
    diag.responde = true;
    diag.lecturasOk++;
    diag.tUltimaOk = millis();
  }

  // Solo avisa cuando CAMBIA (para no llenar el monitor cada segundo)
  if (diag.responde != respondiaAntes) {
    respondiaAntes = diag.responde;
    if (diag.responde) {
      Serial.printf("[PZEM] responde: %.1f V | %.3f A | %.1f W | %.3f kWh | FP %.2f | %.1f Hz\n",
                    diag.v, diag.i, diag.p, diag.energia, diag.fp, diag.frec);
    } else {
      Serial.printf("[PZEM] NO responde%s\n",
                    modo == ModoMedicion::SIMULADO
                      ? " (normal sin 120 V; en modo sim la proteccion usa el simulador)"
                      : "");
    }
  }
  return diag.responde;
}

bool medicion_leer(Evento &e) {
  bool realOk = leerPzemReal();            // se intenta SIEMPRE (diagnóstico)

  if (modo == ModoMedicion::PZEM) {
    if (!realOk) return false;             // -> PZEM_SIN_RESPUESTA -> FALLA_PZEM
    e.tipo = TipoEvento::MEDICION;
    e.v = diag.v; e.i = diag.i; e.p = diag.p;
    e.energia = diag.energia; e.fp = diag.fp; e.frecuencia = diag.frec;
    e.origen = "PZEM";
    return true;
  }

  // ---- modo simulado ----
  if (simMudo) return false;               // comando x: simula "no responde"
  float v = simV;
  float i = rele_get() ? simI : 0.0f;      // sin relé cerrado no circula corriente
  float p = v * i;
  simEnergia += p * (PERIODO_MEDICION_MS / 1000.0f) / 3600.0f / 1000.0f;  // W·s -> kWh
  e.tipo = TipoEvento::MEDICION;
  e.v = v; e.i = i; e.p = p;
  e.energia = simEnergia; e.fp = 1.0f; e.frecuencia = 60.0f;
  e.origen = "simulador";
  return true;
}

void medicion_setModo(ModoMedicion m) {
  modo = m;
  Serial.printf("[Medicion] modo %s: la proteccion usa %s\n", medicion_nombreModo(m),
                m == ModoMedicion::PZEM ? "el PZEM REAL" : "el SIMULADOR");
}
ModoMedicion medicion_getModo() { return modo; }
const char* medicion_nombreModo(ModoMedicion m) {
  return m == ModoMedicion::PZEM ? "pzem" : "sim";
}
DiagnosticoPzem medicion_diagnostico() { return diag; }

void  medicion_simularVoltaje(float v)   { simV = v; }
void  medicion_simularCorriente(float i) { simI = i; }
bool  medicion_alternarMudo()            { simMudo = !simMudo; return simMudo; }
float medicion_simV()                    { return simV; }
float medicion_simI()                    { return simI; }
bool  medicion_simMudo()                 { return simMudo; }
