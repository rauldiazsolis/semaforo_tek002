#pragma once

#include "semaforo/semaforo_canal.h"
#include <Arduino.h>
#include <cstddef>
#include <cstring>

class CanalSerial : public ICanalComandos {
private:
  char lineaBuffer[184] = {0};
  std::size_t pos = 0;
  bool descartarHastaSalto = false;

  char comandoWifiPendiente[112] = {0};
  bool hayComandoWifi = false;
  char comandoMqttPendiente[184] = {0};
  bool hayComandoMqtt = false;
  char comandoWebPendiente[112] = {0};
  bool hayComandoWeb = false;
  bool hayComandoStatus = false;
  bool hayComandoAp = false;

  bool modoAutoConocido = false;
  bool estadoInicialNotificado = false;

public:
  bool leerComando(char *buffer, std::size_t maxLen) override {
    if (buffer == nullptr || maxLen == 0) return false;

    while (Serial.available() > 0) {
      int byteLeido = Serial.read();
      if (byteLeido < 0) break;

      char c = static_cast<char>(byteLeido);
      if (c == '\r') continue;

      if (c == '\n') {
        bool lineaCompleta = (!descartarHastaSalto && pos > 0);
        lineaBuffer[pos] = '\0';
        pos = 0;
        descartarHastaSalto = false;

        if (!lineaCompleta) continue;

        if (std::strncmp(lineaBuffer, "WIFI:", 5) == 0) {
          std::strncpy(comandoWifiPendiente, lineaBuffer,
                       sizeof(comandoWifiPendiente) - 1);
          comandoWifiPendiente[sizeof(comandoWifiPendiente) - 1] = '\0';
          hayComandoWifi = true;
          continue;
        }

        if (std::strncmp(lineaBuffer, "MQTT:", 5) == 0) {
          std::strncpy(comandoMqttPendiente, lineaBuffer,
                       sizeof(comandoMqttPendiente) - 1);
          comandoMqttPendiente[sizeof(comandoMqttPendiente) - 1] = '\0';
          hayComandoMqtt = true;
          continue;
        }

        if (std::strcmp(lineaBuffer, "STATUS") == 0) {
          hayComandoStatus = true;
          continue;
        }

        if (std::strcmp(lineaBuffer, "AP") == 0) {
          hayComandoAp = true;
          continue;
        }

        if (std::strncmp(lineaBuffer, "WEB:", 4) == 0) {
          std::strncpy(comandoWebPendiente, lineaBuffer,
                       sizeof(comandoWebPendiente) - 1);
          comandoWebPendiente[sizeof(comandoWebPendiente) - 1] = '\0';
          hayComandoWeb = true;
          continue;
        }

        std::strncpy(buffer, lineaBuffer, maxLen - 1);
        buffer[maxLen - 1] = '\0';
        return true;
      }

      if (descartarHastaSalto) continue;

      if (pos + 1 >= sizeof(lineaBuffer)) {
        descartarHastaSalto = true;
        pos = 0;
        continue;
      }

      lineaBuffer[pos++] = c;
    }

    return false;
  }

  bool leerComandoWifi(char *buffer, std::size_t maxLen) {
    if (!hayComandoWifi || buffer == nullptr || maxLen == 0) return false;
    std::strncpy(buffer, comandoWifiPendiente, maxLen - 1);
    buffer[maxLen - 1] = '\0';
    hayComandoWifi = false;
    return true;
  }

  bool leerComandoMqtt(char *buffer, std::size_t maxLen) {
    if (!hayComandoMqtt || buffer == nullptr || maxLen == 0) return false;
    std::strncpy(buffer, comandoMqttPendiente, maxLen - 1);
    buffer[maxLen - 1] = '\0';
    hayComandoMqtt = false;
    return true;
  }

  bool leerComandoWeb(char *buffer, std::size_t maxLen) {
    if (!hayComandoWeb || buffer == nullptr || maxLen == 0) return false;
    std::strncpy(buffer, comandoWebPendiente, maxLen - 1);
    buffer[maxLen - 1] = '\0';
    hayComandoWeb = false;
    return true;
  }

  bool leerComandoStatus() {
    if (!hayComandoStatus) return false;
    hayComandoStatus = false;
    return true;
  }

  bool leerComandoAp() {
    if (!hayComandoAp) return false;
    hayComandoAp = false;
    return true;
  }

  void notificarEstado(EstadoSemaforo estado, bool modoAuto) override {
    (void)estado;
    if (!estadoInicialNotificado) {
      estadoInicialNotificado = true;
      modoAutoConocido = modoAuto;
      return;
    }
    if (modoAutoConocido != modoAuto) {
      modoAutoConocido = modoAuto;
      Serial.println(modoAuto ? "Modo: AUTO" : "Modo: MANUAL");
    }
  }

  void notificarMensaje(const char *mensaje) override {
    if (mensaje == nullptr) return;
    Serial.println(mensaje);
  }
};

