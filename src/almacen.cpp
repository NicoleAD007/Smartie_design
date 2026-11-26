#include <Arduino.h>
#include <Preferences.h>
#include "almacen.h"
#include "config.h"

static Preferences prefs;
static DatosGuardados cache = { false, false, TARIFA_DEFECTO_COP_KWH };

void almacen_init() {
  prefs.begin("smartie", false);   // espacio "smartie", modo lectura/escritura
}

DatosGuardados almacen_cargar() {
  cache.rele           = prefs.getBool("rele", false);
  cache.fallaCorriente = prefs.getBool("fallaI", false);
  cache.tarifa         = prefs.getFloat("tarifa", TARIFA_DEFECTO_COP_KWH);
  return cache;
}

DatosGuardados almacen_copia() {
  return cache;
}

void almacen_guardarRele(bool on) {
  if (on == cache.rele) return;            // no cambió: no se escribe
  prefs.putBool("rele", on);
  cache.rele = on;
  Serial.printf("[NVS] guardado rele=%s\n", on ? "ON" : "OFF");
}

void almacen_guardarFallaCorriente(bool pendiente) {
  if (pendiente == cache.fallaCorriente) return;
  prefs.putBool("fallaI", pendiente);
  cache.fallaCorriente = pendiente;
  Serial.printf("[NVS] guardado fallaI=%s\n", pendiente ? "SI" : "NO");
}

void almacen_guardarTarifa(float copKwh) {
  if (copKwh == cache.tarifa) return;
  prefs.putFloat("tarifa", copKwh);
  cache.tarifa = copKwh;
  Serial.printf("[NVS] guardado tarifa=%.1f COP/kWh\n", copKwh);
}

void almacen_borrar() {
  prefs.clear();
  cache = { false, false, TARIFA_DEFECTO_COP_KWH };
  Serial.println("[NVS] memoria borrada (valores por defecto)");
}
