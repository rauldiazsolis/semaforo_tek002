#pragma once

#include "semaforo/semaforo_canal.h"
#include <Arduino.h>
#include <BLE.h>
#include <cstdio>
#include <cstring>

class CanalBLE : public ICanalComandos {
private:
  static constexpr const char *SERVICE_UUID =
      "4fafc201-1fb5-459e-8fcc-c5c9c331914b";
  static constexpr const char *CHAR_COMANDO_UUID =
      "beb5483e-36e1-4688-b7f5-ea07361b26a8";
  static constexpr const char *CHAR_ESTADO_UUID =
      "beb5483f-36e1-4688-b7f5-ea07361b26a8";

  const char *nombreDispositivo;
  BLECharacteristic charEstado;
  portMUX_TYPE mux;
  char comandoPendiente[48];
  bool hayComando;
  char comandoWifiPendiente[112];
  bool hayComandoWifi;
  char comandoMqttPendiente[184];
  bool hayComandoMqtt;
  char comandoWebPendiente[112];
  bool hayComandoWeb;

  static const char *nombreCortoEstado(EstadoSemaforo estado) {
    switch (estado) {
    case EstadoSemaforo::ROJO:
      return "ROJO";
    case EstadoSemaforo::AMARILLO:
      return "AMARILLO";
    case EstadoSemaforo::VERDE:
      return "VERDE";
    default:
      return "DESCONOCIDO";
    }
  }

public:
  CanalBLE(const char *nombre = "Semaforo")
      : nombreDispositivo(nombre), mux(portMUX_INITIALIZER_UNLOCKED),
        comandoPendiente{0}, hayComando(false), comandoWifiPendiente{0},
        hayComandoWifi(false), comandoMqttPendiente{0}, hayComandoMqtt(false),
        comandoWebPendiente{0}, hayComandoWeb(false) {}

  void establecerNombre(const char *nombre) {
    if (nombre == nullptr || nombre[0] == '\0') return;
    nombreDispositivo = nombre;
  }

  void iniciar() {
    BTStatus st = BLE.begin(nombreDispositivo);
    if (!st) {
      Serial.print("BLE.begin error: ");
      Serial.println(st.toString());
      return;
    }

    BLEServer servidor = BLE.createServer();
    servidor.advertiseOnDisconnect(true);

    BLEService servicio = servidor.createService(BLEUUID(SERVICE_UUID));

    BLECharacteristic charComando = servicio.createCharacteristic(
        BLEUUID(CHAR_COMANDO_UUID), BLEProperty::Write | BLEProperty::WriteNR,
        BLEPermission::WriteOpen);

    charComando.onWrite([this](BLECharacteristic &chr, const BLEConnInfo &conn) {
      size_t len = 0;
      const uint8_t *data = chr.getValue(&len);
      if (data == nullptr || len == 0) return;

      bool esComandoWifi = len >= 5 && std::memcmp(data, "WIFI:", 5) == 0;
      bool esComandoMqtt = len >= 5 && std::memcmp(data, "MQTT:", 5) == 0;
      bool esComandoWeb = len >= 4 && std::memcmp(data, "WEB:", 4) == 0;
      char *destino = comandoPendiente;
      size_t maxCopia = sizeof(comandoPendiente) - 1;
      if (esComandoWifi) {
        destino = comandoWifiPendiente;
        maxCopia = sizeof(comandoWifiPendiente) - 1;
      } else if (esComandoMqtt) {
        destino = comandoMqttPendiente;
        maxCopia = sizeof(comandoMqttPendiente) - 1;
      } else if (esComandoWeb) {
        destino = comandoWebPendiente;
        maxCopia = sizeof(comandoWebPendiente) - 1;
      }
      if (len > maxCopia) len = maxCopia;

      portENTER_CRITICAL(&mux);
      std::memcpy(destino, data, len);
      destino[len] = '\0';
      if (esComandoWifi) {
        hayComandoWifi = true;
      } else if (esComandoMqtt) {
        hayComandoMqtt = true;
      } else if (esComandoWeb) {
        hayComandoWeb = true;
      } else {
        hayComando = true;
      }
      portEXIT_CRITICAL(&mux);
    });

    charEstado = servicio.createCharacteristic(
        BLEUUID(CHAR_ESTADO_UUID), BLEProperty::Read | BLEProperty::Notify,
        BLEPermission::ReadOpen);

    servidor.start();

    BLEAdvertising advertising = BLE.getAdvertising();
    advertising.setName(nombreDispositivo);
    advertising.addServiceUUID(BLEUUID(SERVICE_UUID));
    advertising.setScanResponse(true);
    st = advertising.start();
    Serial.print("BLE advertising: ");
    Serial.println(st ? "OK" : st.toString());
  }

  bool leerComando(char *buffer, std::size_t maxLen) override {
    if (buffer == nullptr || maxLen == 0) return false;

    portENTER_CRITICAL(&mux);
    if (!hayComando) {
      portEXIT_CRITICAL(&mux);
      return false;
    }
    std::strncpy(buffer, comandoPendiente, maxLen - 1);
    buffer[maxLen - 1] = '\0';
    hayComando = false;
    portEXIT_CRITICAL(&mux);
    return true;
  }

  bool leerComandoWifi(char *buffer, std::size_t maxLen) {
    if (buffer == nullptr || maxLen == 0) return false;

    portENTER_CRITICAL(&mux);
    if (!hayComandoWifi) {
      portEXIT_CRITICAL(&mux);
      return false;
    }
    std::strncpy(buffer, comandoWifiPendiente, maxLen - 1);
    buffer[maxLen - 1] = '\0';
    hayComandoWifi = false;
    portEXIT_CRITICAL(&mux);
    return true;
  }

  bool leerComandoMqtt(char *buffer, std::size_t maxLen) {
    if (buffer == nullptr || maxLen == 0) return false;

    portENTER_CRITICAL(&mux);
    if (!hayComandoMqtt) {
      portEXIT_CRITICAL(&mux);
      return false;
    }
    std::strncpy(buffer, comandoMqttPendiente, maxLen - 1);
    buffer[maxLen - 1] = '\0';
    hayComandoMqtt = false;
    portEXIT_CRITICAL(&mux);
    return true;
  }

  bool leerComandoWeb(char *buffer, std::size_t maxLen) {
    if (buffer == nullptr || maxLen == 0) return false;

    portENTER_CRITICAL(&mux);
    if (!hayComandoWeb) {
      portEXIT_CRITICAL(&mux);
      return false;
    }
    std::strncpy(buffer, comandoWebPendiente, maxLen - 1);
    buffer[maxLen - 1] = '\0';
    hayComandoWeb = false;
    portEXIT_CRITICAL(&mux);
    return true;
  }

  void notificarEstado(EstadoSemaforo estado, bool modoAuto) override {
    if (!charEstado) return;

    char texto[24];
    std::snprintf(texto, sizeof(texto), "%s|%s", nombreCortoEstado(estado),
                  modoAuto ? "AUTO" : "MANUAL");
    charEstado.setValue(reinterpret_cast<const uint8_t *>(texto),
                        std::strlen(texto));
    charEstado.notify();
  }

  void notificarMensaje(const char *mensaje) override {
    if (!charEstado || mensaje == nullptr) return;
    charEstado.setValue(reinterpret_cast<const uint8_t *>(mensaje),
                        std::strlen(mensaje));
    charEstado.notify();
  }
};
