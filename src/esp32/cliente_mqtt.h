#pragma once

#include "esp32/mqtt_secreto.h"
#include <Arduino.h>
#include <cstring>
#include <mqtt_client.h>

class ClienteMqttESP32 {
private:
  esp_mqtt_client_handle_t cliente = nullptr;
  bool iniciado = false;
  bool avisoSinConfig = false;

  volatile bool conectado = false;
  volatile bool evConectado = false;
  volatile bool evDesconectado = false;
  volatile bool evError = false;

  static bool tieneConfigValida() {
    if (MQTT_HOST == nullptr || std::strlen(MQTT_HOST) == 0) return false;
    return std::strcmp(MQTT_HOST, "TU-CLUSTER.s1.eu.hivemq.cloud") != 0;
  }

  static void onMqttEvent(void *handlerArgs, esp_event_base_t base,
                          int32_t eventId, void *eventData) {
    (void)base;
    (void)eventData;
    auto *self = static_cast<ClienteMqttESP32 *>(handlerArgs);
    if (self == nullptr) return;

    switch (static_cast<esp_mqtt_event_id_t>(eventId)) {
    case MQTT_EVENT_CONNECTED:
      self->conectado = true;
      self->evConectado = true;
      break;
    case MQTT_EVENT_DISCONNECTED:
      self->conectado = false;
      self->evDesconectado = true;
      break;
    case MQTT_EVENT_ERROR:
      self->evError = true;
      break;
    default:
      break;
    }
  }

  void iniciarCliente() {
    if (iniciado) return;

    if (!tieneConfigValida()) {
      if (!avisoSinConfig) {
        avisoSinConfig = true;
        Serial.println("MQTT: configure src/esp32/mqtt_secreto.h para conectar");
      }
      return;
    }

    if (cliente == nullptr) {
      esp_mqtt_client_config_t cfg = {};
      cfg.broker.address.hostname = MQTT_HOST;
      cfg.broker.address.transport = MQTT_TRANSPORT_OVER_SSL;
      cfg.broker.address.port = static_cast<uint32_t>(MQTT_PUERTO);
      cfg.broker.verification.certificate = MQTT_CA_CERT;
      cfg.credentials.username = MQTT_USUARIO;
      cfg.credentials.authentication.password = MQTT_CLAVE;

      cliente = esp_mqtt_client_init(&cfg);
      if (cliente == nullptr) {
        Serial.println("MQTT: error al inicializar cliente");
        return;
      }
      esp_mqtt_client_register_event(cliente, MQTT_EVENT_ANY, &onMqttEvent,
                                     this);
    }

    esp_err_t err = esp_mqtt_client_start(cliente);
    if (err != ESP_OK) {
      Serial.print("MQTT: error al iniciar (");
      Serial.print(err);
      Serial.println(")");
      return;
    }

    iniciado = true;
    Serial.print("MQTT: conectando por TLS a ");
    Serial.print(MQTT_HOST);
    Serial.print(":");
    Serial.print(MQTT_PUERTO);
    Serial.print(" | Heap: ");
    Serial.print(ESP.getFreeHeap());
    Serial.print(" B | MaxAlloc: ");
    Serial.print(ESP.getMaxAllocHeap());
    Serial.println(" B");
  }

  void detenerCliente() {
    if (!iniciado || cliente == nullptr) return;
    esp_mqtt_client_stop(cliente);
    iniciado = false;
    conectado = false;
  }

  void procesarEventosSerial() {
    if (evConectado) {
      evConectado = false;
      Serial.print("MQTT: conectado por TLS (8883) | Heap libre: ");
      Serial.print(ESP.getFreeHeap());
      Serial.println(" B");
    }
    if (evDesconectado) {
      evDesconectado = false;
      Serial.println("MQTT: desconectado");
    }
    if (evError) {
      evError = false;
      Serial.println("MQTT: error TLS/conexion");
    }
  }

public:
  bool estaConectado() const { return conectado; }

  void tick(bool wifiStaConectado) {
    if (wifiStaConectado) {
      iniciarCliente();
    } else {
      detenerCliente();
    }
    procesarEventosSerial();
  }
};

