#include <Arduino.h>
#include "ble.h"
#include "config.h"

#if HABILITAR_BLE
#include <NimBLEDevice.h>
#include "cola.h"
#include "estados.h"
#include "rele.h"

static NimBLEServer*         servidor   = nullptr;
static NimBLECharacteristic* carRele    = nullptr;
static NimBLECharacteristic* carEstado  = nullptr;
static volatile bool conectado = false;
static volatile bool reportePendiente = false;
static volatile bool estadoReporte = false;
static unsigned long tEstado = 0;

// Guarda un texto como valor de una característica (bytes + longitud exacta)
static void ponerTexto(NimBLECharacteristic* c, const char* txt) {
  c->setValue(reinterpret_cast<const uint8_t*>(txt), strlen(txt));
}

// ---------------------------------------------------------------------
//  Conexión / desconexión del celular
// ---------------------------------------------------------------------
class CallbacksServidor : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer* s, NimBLEConnInfo& info) override {
    conectado = true;
    Serial.printf("[BLE] celular conectado (%s)\n", info.getAddress().toString().c_str());
  }
  void onDisconnect(NimBLEServer* s, NimBLEConnInfo& info, int razon) override {
    conectado = false;
    Serial.println("[BLE] celular desconectado; anunciando de nuevo");
    NimBLEDevice::startAdvertising();
  }
};

// ---------------------------------------------------------------------
//  El celular escribe en la característica "rele"
// ---------------------------------------------------------------------
class CallbacksRele : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* c, NimBLEConnInfo& info) override {
    std::string v = c->getValue();
    // Acepta "1"/"0", "on"/"off", o el byte 0x01/0x00
    bool on;
    if (v == "1" || v == "on" || v == "ON" || (v.size() == 1 && v[0] == 0x01))       on = true;
    else if (v == "0" || v == "off" || v == "OFF" || (v.size() == 1 && v[0] == 0x00)) on = false;
    else {
      Serial.printf("[BLE] valor no valido: \"%s\" (usa 1 o 0)\n", v.c_str());
      return;
    }
    Serial.printf("[BLE] orden recibida: %s\n", on ? "ENCENDER" : "APAGAR");
    Evento ev = { on ? TipoEvento::ORDEN_ON : TipoEvento::ORDEN_OFF, 0, 0, 0, "bluetooth", 0, 0, 0, 0 };
    cola_enviar(ev);
    ble_reportarEstado(rele_get());      // si se rechaza, el celular ve el estado real
  }
};

static void actualizarTextoEstado(bool notificar) {
  Medicion m = estados_ultimaMedicion();
  char txt[64];
  snprintf(txt, sizeof(txt), "%s;%s;%.1fV;%.2fA;%.1fW",
           estados_nombre(estados_get()), rele_get() ? "ON" : "OFF", m.v, m.i, m.p);
  ponerTexto(carEstado, txt);
  if (notificar && conectado) carEstado->notify();
}

// ---------------------------------------------------------------------
void ble_init() {
  NimBLEDevice::init(NOMBRE_BLE);
  servidor = NimBLEDevice::createServer();
  servidor->setCallbacks(new CallbacksServidor());

  NimBLEService* servicio = servidor->createService(BLE_UUID_SERVICIO);
  carRele = servicio->createCharacteristic(
      BLE_UUID_RELE, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::NOTIFY);
  carRele->setCallbacks(new CallbacksRele());
  ponerTexto(carRele, rele_get() ? "1" : "0");

  carEstado = servicio->createCharacteristic(
      BLE_UUID_ESTADO, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
  actualizarTextoEstado(false);

  servidor->start();
  NimBLEAdvertising* anuncio = NimBLEDevice::getAdvertising();
  anuncio->setName(NOMBRE_BLE);
  anuncio->addServiceUUID(BLE_UUID_SERVICIO);
  anuncio->start();
  Serial.printf("[BLE] anunciando como \"%s\"\n", NOMBRE_BLE);
}

void ble_update() {
  // Cambió el relé: actualizar y notificar "rele"
  if (reportePendiente) {
    reportePendiente = false;
    ponerTexto(carRele, estadoReporte ? "1" : "0");
    if (conectado) carRele->notify();
    actualizarTextoEstado(true);
  }
  // Cada segundo: actualizar "estado" (mediciones)
  if (millis() - tEstado >= PERIODO_BLE_ESTADO_MS) {
    tEstado = millis();
    actualizarTextoEstado(true);
  }
}

bool ble_conectado() { return conectado; }

void ble_reportarEstado(bool on) {
  estadoReporte = on;
  reportePendiente = true;
}

#else   // ---- BLE deshabilitado en config.h ----
void ble_init() { Serial.println("[BLE] deshabilitado en config.h"); }
void ble_update() {}
bool ble_conectado() { return false; }
void ble_reportarEstado(bool) {}
#endif
