#include <Arduino.h>
#include "estados.h"
#include "config.h"
#include "rele.h"
#include "almacen.h"
#include "conectividad.h"
#include "ble.h"
#include "traza.h"

// ---------------------------------------------------------------------
//  Variables de la máquina de estados (solo las toca tProteccion)
// ---------------------------------------------------------------------
static volatile Estado estado = Estado::INICIO;
static float tarifa = TARIFA_DEFECTO_COP_KWH;
static bool  releInicial = false;            // último estado guardado (para restaurar)
static bool  releAntesFallaTension = false;  // a qué estado volver tras el rearme automático
static unsigned long tArranque = 0;

static bool contandoSobretension = false;    // V > 135 V: ¿desde cuándo?
static unsigned long tSobretension = 0;
static bool contandoRearme = false;          // V en 105-130 V: ¿desde cuándo?
static unsigned long tRearme = 0;

static Medicion ultima = { 0, 0, 0, 0, 0, 0, false, 0 };

static unsigned long tFalla = 0;             // millis() al entrar en la última falla
static uint32_t tEntradaUs = 0;              // instante de la entrada que se está procesando
static volatile uint32_t tCambioReleUs = 0;  // cuándo cambió el relé por última vez
static volatile uint32_t tEntradaCambioUs = 0; // ...y la entrada que lo causó

// ---------------------------------------------------------------------
const char* estados_nombre(Estado e) {
  switch (e) {
    case Estado::INICIO:          return "INICIO";
    case Estado::OPERACION:       return "OPERACION";
    case Estado::FALLA_CORRIENTE: return "FALLA_CORRIENTE";
    case Estado::FALLA_TENSION:   return "FALLA_TENSION";
    case Estado::FALLA_PZEM:      return "FALLA_PZEM";
  }
  return "?";
}

static void cambiarEstado(Estado nuevo, const char* motivo) {
  Serial.printf("[Estado] %s -> %s (%s)\n", estados_nombre(estado), estados_nombre(nuevo), motivo);
  estado = nuevo;
}

// guardar = true: es una decisión del usuario y se guarda en la NVS.
// guardar = false: la protección abre el relé, pero se recuerda lo que el usuario quería.
static void ponerRele(bool on, const char* origen, bool guardar) {
  if (rele_get() != on) {
    rele_set(on);
    uint32_t t = micros();
    tCambioReleUs = t;
    tEntradaCambioUs = tEntradaUs;
    traza("SALIDA: GPIO%u = %s (rele %s) | entrada -> rele: %lu us",
          PIN_RELE, (on == RELE_ACTIVO_ALTO) ? "HIGH" : "LOW", on ? "ON" : "OFF",
          (unsigned long)(t - tEntradaUs));
    Serial.printf("[Rele] %s (%s)\n", on ? "ON - carga conectada" : "OFF - carga desconectada", origen);
    conect_reportarEstado(on);   // la app / Google / SmartThings ven el cambio
    ble_reportarEstado(on);      // el celular conectado por Bluetooth también
  }
  if (guardar) almacen_guardarRele(on);
}

static void entrarFalla(Estado falla, const char* motivo) {
  if (falla == Estado::FALLA_TENSION) {
    releAntesFallaTension = (estado == Estado::INICIO) ? releInicial : rele_get();
  }
  ponerRele(false, "proteccion", false);
  if (falla == Estado::FALLA_CORRIENTE) almacen_guardarFallaCorriente(true);
  contandoSobretension = false;
  contandoRearme = false;
  tFalla = millis();
  cambiarEstado(falla, motivo);
}

// Un rearme manual solo vale si llega al menos REARME_MIN_MS después de la falla.
static bool rearmeDemasiadoPronto() {
  unsigned long dt = millis() - tFalla;
  if (dt < REARME_MIN_MS) {
    Serial.printf("[Rearme] IGNORADO: la orden llego %lu ms despues de la falla (minimo %lu ms)\n",
                  dt, REARME_MIN_MS);
    return true;
  }
  return false;
}

static bool pzemRespondeHace(unsigned long ms) {
  return ultima.valida && (millis() - ultima.t) < ms;
}

// ---------------------------------------------------------------------
//  Órdenes: botón, app/voz, monitor serie
// ---------------------------------------------------------------------
static void atenderOrden(const Evento &e) {
  switch (estado) {
    case Estado::OPERACION: {
      bool deseado;
      if      (e.tipo == TipoEvento::ORDEN_ON)  deseado = true;
      else if (e.tipo == TipoEvento::ORDEN_OFF) deseado = false;
      else                                      deseado = !rele_get();  // botón o conmutar
      ponerRele(deseado, e.origen, true);
      break;
    }

    case Estado::FALLA_CORRIENTE:            // rearme MANUAL
      if (rearmeDemasiadoPronto()) break;
      almacen_guardarFallaCorriente(false);
      ponerRele(false, "rearme", true);
      cambiarEstado(Estado::OPERACION, "rearme manual tras sobrecorriente");
      Serial.println("[Rearme] revisa el aparato conectado antes de volver a encender");
      break;

    case Estado::FALLA_PZEM:                 // rearme MANUAL, solo si el PZEM volvió
      if (rearmeDemasiadoPronto()) break;
      if (pzemRespondeHace(PZEM_RECIENTE_MS)) {
        ponerRele(false, "rearme", true);
        cambiarEstado(Estado::OPERACION, "rearme manual: el PZEM volvio a medir");
      } else {
        Serial.println("[Rearme] RECHAZADO: el PZEM sigue sin responder");
      }
      break;

    case Estado::FALLA_TENSION:              // se rearma sola
      if (e.tipo == TipoEvento::ORDEN_OFF) {
        releAntesFallaTension = false;
        Serial.println("[Orden] aceptada: al rearmarse quedara en OFF");
      } else {
        Serial.println("[Orden] RECHAZADA: falla de tension; se rearma sola cuando el voltaje vuelva a rango");
      }
      break;

    case Estado::INICIO:
      Serial.println("[Orden] ignorada: Smartie esta iniciando (esperando la primera medicion)");
      break;
  }
}

// ---------------------------------------------------------------------
//  Mediciones: aquí está la PROTECCIÓN
// ---------------------------------------------------------------------
static void atenderMedicion(const Evento &e) {
  unsigned long ahora = millis();
  ultima = { e.v, e.i, e.p, e.energia, e.fp, e.frecuencia, true, ahora };
  char motivo[64];

  switch (estado) {
    case Estado::INICIO:
      if (e.v >= V_MIN && e.v <= V_MAX) {
        cambiarEstado(Estado::OPERACION, "primera medicion valida");
        ponerRele(releInicial, "restaurar ultimo estado", false);
      } else {
        snprintf(motivo, sizeof(motivo), "voltaje fuera de rango al iniciar: %.1f V", e.v);
        entrarFalla(Estado::FALLA_TENSION, motivo);
      }
      break;

    case Estado::OPERACION:
      // 1) Sobrecorriente: corte inmediato
      if (e.i > I_MAX_A) {
        snprintf(motivo, sizeof(motivo), "sobrecorriente: %.2f A > %.1f A", e.i, I_MAX_A);
        entrarFalla(Estado::FALLA_CORRIENTE, motivo);
        return;
      }
      // 2) Subtensión: corte inmediato
      if (e.v < V_MIN) {
        snprintf(motivo, sizeof(motivo), "subtension: %.1f V < %.0f V", e.v, V_MIN);
        entrarFalla(Estado::FALLA_TENSION, motivo);
        return;
      }
      // 3) Sobretensión: solo si se SOSTIENE 2 s
      if (e.v > V_MAX) {
        if (!contandoSobretension) {
          contandoSobretension = true;
          tSobretension = ahora;
          Serial.printf("[Proteccion] sobretension %.1f V: vigilando %lu ms\n", e.v, V_MAX_SOSTENIDO_MS);
        } else if (ahora - tSobretension >= V_MAX_SOSTENIDO_MS) {
          snprintf(motivo, sizeof(motivo), "sobretension sostenida: %.1f V > %.0f V", e.v, V_MAX);
          entrarFalla(Estado::FALLA_TENSION, motivo);
        }
      } else if (contandoSobretension) {
        contandoSobretension = false;
        Serial.println("[Proteccion] el voltaje volvio a la normalidad antes de 2 s");
      }
      break;

    case Estado::FALLA_TENSION:
      // Rearme automático: 10 s SEGUIDOS en el rango seguro (histéresis)
      if (e.v >= V_REARME_MIN && e.v <= V_REARME_MAX) {
        if (!contandoRearme) {
          contandoRearme = true;
          tRearme = ahora;
          Serial.printf("[Rearme] voltaje en rango (%.1f V): esperando %lu s\n", e.v, REARME_TENSION_MS / 1000);
        } else if (ahora - tRearme >= REARME_TENSION_MS) {
          contandoRearme = false;
          cambiarEstado(Estado::OPERACION, "rearme automatico");
          ponerRele(releAntesFallaTension, "rearme automatico", true);
        }
      } else if (contandoRearme) {
        contandoRearme = false;
        Serial.printf("[Rearme] el voltaje salio del rango (%.1f V): se reinicia la cuenta\n", e.v);
      }
      break;

    case Estado::FALLA_CORRIENTE:
    case Estado::FALLA_PZEM:
      break;   // se rearman a mano; la medición solo se registra
  }
}

// ---------------------------------------------------------------------
//  Interfaz pública
// ---------------------------------------------------------------------
void estados_init() {
  almacen_init();
  DatosGuardados d = almacen_cargar();
  tarifa      = d.tarifa;
  releInicial = d.rele;
  tArranque   = millis();
  estado      = Estado::INICIO;

  Serial.printf("[NVS] cargado: rele=%s | fallaI=%s | tarifa=%.1f COP/kWh\n",
                d.rele ? "ON" : "OFF", d.fallaCorriente ? "SI" : "NO", d.tarifa);

  if (d.fallaCorriente) {
    entrarFalla(Estado::FALLA_CORRIENTE, "falla de corriente pendiente de antes del reinicio");
  } else {
    Serial.println("[Inicio] rele en OFF, esperando la primera medicion valida...");
  }
}

void estados_procesar(const Evento &e) {
  tEntradaUs = e.t_us;
  switch (e.tipo) {
    case TipoEvento::BOTON_CORTA:
    case TipoEvento::ORDEN_ON:
    case TipoEvento::ORDEN_OFF:
    case TipoEvento::ORDEN_CONMUTAR:
      atenderOrden(e);
      break;

    case TipoEvento::MEDICION:
      atenderMedicion(e);
      break;

    case TipoEvento::PZEM_SIN_RESPUESTA:
      if (estado != Estado::FALLA_PZEM && estado != Estado::FALLA_CORRIENTE) {
        entrarFalla(Estado::FALLA_PZEM, "el PZEM no responde");
      }
      break;

    case TipoEvento::NUEVA_TARIFA:
      tarifa = e.v;
      almacen_guardarTarifa(tarifa);
      break;

    case TipoEvento::BORRAR_MEMORIA:
      almacen_borrar();
      tarifa = TARIFA_DEFECTO_COP_KWH;
      break;
  }
}

void estados_revisarTiempos() {
  // Red de seguridad: si no llegan mediciones (tarea colgada, cable suelto...)
  if (estado == Estado::FALLA_PZEM || estado == Estado::FALLA_CORRIENTE) return;
  unsigned long referencia = ultima.valida ? ultima.t : tArranque;
  if (millis() - referencia > TIMEOUT_MEDICION_MS) {
    entrarFalla(Estado::FALLA_PZEM, "no llegan mediciones hace mas de 5 s");
  }
}

Estado   estados_get()            { return estado; }
Medicion estados_ultimaMedicion() { return ultima; }
float    estados_tarifa()         { return tarifa; }
uint32_t estados_tCambioReleUs()  { return tCambioReleUs; }
uint32_t estados_tEntradaCambioUs() { return tEntradaCambioUs; }
