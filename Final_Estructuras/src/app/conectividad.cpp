#include <Arduino.h>
#include "conectividad.h"
#include "config.h"

#if HABILITAR_SINRIC
#include <WiFi.h>
#include <SinricPro.h>
#include <SinricProSwitch.h>
#include "secrets.h"
#include "cola.h"
#include "estados.h"
#include "rele.h"

static volatile bool nubeOk = false;
static bool wifiAntes = false;
static volatile bool reportePendiente = false;   // hay que avisar a la app
static volatile bool estadoReporte = false;

// ---------------------------------------------------------------------
// Llega una orden ON/OFF desde la app o el asistente de voz.
// Corre dentro de SinricPro.handle(), es decir, en tConectividad.
// ---------------------------------------------------------------------
static bool onPowerState(const String &deviceId, bool &state) {
  Estado e = estados_get();
  Serial.printf("[Sinric] orden recibida: %s\n", state ? "ENCENDER" : "APAGAR");

  Evento ev = { state ? TipoEvento::ORDEN_ON : TipoEvento::ORDEN_OFF, 0, 0, 0, "app/voz", 0, 0, 0, 0 };
  cola_enviar(ev);                       // tProteccion decide

  if (e != Estado::OPERACION) {
    // En falla o iniciando: la orden se usa como rearme (si aplica) pero la
    // app NO debe mostrar "encendido". Se responde false y luego se reporta
    // el estado real.
    Serial.printf("[Sinric] Smartie en %s: la app vera el estado real\n", estados_nombre(e));
    state = rele_get();
    conect_reportarEstado(rele_get());
    return false;
  }
  return true;
}

void conect_init() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.printf("[WiFi] conectando a \"%s\" (en segundo plano)...\n", WIFI_SSID);

  SinricProSwitch &sw = SinricPro[SWITCH_ID];
  sw.onPowerState(onPowerState);
  SinricPro.onConnected([]() {
    nubeOk = true;
    Serial.println("[Sinric] conectado a la nube");
    conect_reportarEstado(rele_get());   // la app muestra el estado real al conectar
  });
  SinricPro.onDisconnected([]() {
    nubeOk = false;
    Serial.println("[Sinric] desconectado de la nube");
  });
  SinricPro.begin(APP_KEY, APP_SECRET);
}

void conect_update() {
  bool w = (WiFi.status() == WL_CONNECTED);
  if (w != wifiAntes) {
    wifiAntes = w;
    if (w) Serial.printf("[WiFi] conectado. IP: %s | senal: %d dBm\n",
                         WiFi.localIP().toString().c_str(), WiFi.RSSI());
    else  { Serial.println("[WiFi] desconectado: reintentando solo..."); nubeOk = false; }
  }
  if (!w) return;                        // sin Wi-Fi no hay nube que atender

  SinricPro.handle();

  if (reportePendiente && nubeOk) {
    reportePendiente = false;
    SinricProSwitch &sw = SinricPro[SWITCH_ID];
    sw.sendPowerStateEvent(estadoReporte);
  }
}

bool conect_wifiOk() { return wifiAntes; }
bool conect_nubeOk() { return nubeOk; }

void conect_reportarEstado(bool on) {
  estadoReporte = on;
  reportePendiente = true;
}

void conect_imprimirInfo() {
  Serial.printf("  Wi-Fi: %s | Sinric Pro: %s\n",
                wifiAntes ? "conectado" : "desconectado", nubeOk ? "conectado" : "desconectado");
}

#else   // ---- Sinric deshabilitado en config.h ----
void conect_init() { Serial.println("[WiFi] deshabilitado en config.h"); }
void conect_update() {}
bool conect_wifiOk() { return false; }
bool conect_nubeOk() { return false; }
void conect_reportarEstado(bool) {}
void conect_imprimirInfo() { Serial.println("  Wi-Fi/Sinric: deshabilitado"); }
#endif
