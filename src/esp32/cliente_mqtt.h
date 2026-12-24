#pragma once

#include "esp32/mqtt_secreto.h"
#include "semaforo/semaforo_canal.h"
#include <Arduino.h>
#include <cstdio>
#include <cstring>
#include <mqtt_client.h>

class ClienteMqttESP32 : public ICanalComandos {
private:
  esp_mqtt_client_handle_t cliente = nullptr;
  bool iniciado = false;
  bool avisoSinConfig = false;

  volatile bool conectado = false;
  volatile bool evConectado = false;
  volatile bool evDesconectado = false;
  volatile bool evError = false;

  portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
  char comandoPendiente[48] = {0};
  bool hayComando = false;

  EstadoSemaforo ultimoEstado = EstadoSemaforo::ROJO;
  bool ultimoModoAuto = false;

  char topicoEstado[96] = {0};
  char topicoComando[96] = {0};
  char topicoRespuesta[96] = {0};
  char topicoDisponibilidad[96] = {0};

  static bool tieneConfigValida() {
    if (MQTT_HOST == nullptr || std::strlen(MQTT_HOST) == 0) return false;
    return std::strcmp(MQTT_HOST, "TU-CLUSTER.s1.eu.hivemq.cloud") != 0;
  }

  static const char *nombreEstado(EstadoSemaforo estado) {
    switch (estado) {
    case EstadoSemaforo::ROJO:
      return "ROJO";
    case EstadoSemaforo::AMARILLO:
      return "AMARILLO";
    case EstadoSemaforo::VERDE:
      return "VERDE";
    case EstadoSemaforo::NOCTURNO:
      return "NOCTURNO";
    }
    return "ROJO";
  }

  void construirTopicos() {
    std::snprintf(topicoEstado, sizeof(topicoEstado),
                  "dispositivos/%s/semaforo/estado", MQTT_USUARIO);
    std::snprintf(topicoComando, sizeof(topicoComando),
                  "dispositivos/%s/semaforo/comando", MQTT_USUARIO);
    std::snprintf(topicoRespuesta, sizeof(topicoRespuesta),
                  "dispositivos/%s/semaforo/respuesta", MQTT_USUARIO);
    std::snprintf(topicoDisponibilidad, sizeof(topicoDisponibilidad),
                  "dispositivos/%s/semaforo/disponibilidad", MQTT_USUARIO);
  }

  void publicarDisponibilidadOnline() {
    if (!conectado || cliente == nullptr) return;
    esp_mqtt_client_publish(cliente, topicoDisponibilidad, "online", 0, 1, 1);
  }

  void publicarEstadoActual() {
    if (!conectado || cliente == nullptr) return;
    char payload[64];
    std::snprintf(payload, sizeof(payload),
                  "{\"estado\":\"%s\",\"modoAuto\":%s}",
                  nombreEstado(ultimoEstado), ultimoModoAuto ? "true" : "false");
    esp_mqtt_client_publish(cliente, topicoEstado, payload, 0, 1, 1);
  }

  static void onMqttEvent(void *handlerArgs, esp_event_base_t base,
                          int32_t eventId, void *eventData) {
    (void)base;
    auto *self = static_cast<ClienteMqttESP32 *>(handlerArgs);
    if (self == nullptr) return;

    switch (static_cast<esp_mqtt_event_id_t>(eventId)) {
    case MQTT_EVENT_CONNECTED:
      self->conectado = true;
      self->evConectado = true;
      esp_mqtt_client_subscribe(self->cliente, self->topicoComando, 1);
      break;

    case MQTT_EVENT_DISCONNECTED:
      self->conectado = false;
      self->evDesconectado = true;
      break;

    case MQTT_EVENT_DATA: {
      auto *ev = static_cast<esp_mqtt_event_handle_t>(eventData);
      if (ev == nullptr || ev->data == nullptr || ev->data_len <= 0) break;
      if (ev->current_data_offset != 0) break;

      size_t len = static_cast<size_t>(ev->data_len);
      if (len >= sizeof(self->comandoPendiente)) {
        len = sizeof(self->comandoPendiente) - 1;
      }

      portENTER_CRITICAL(&self->mux);
      std::memcpy(self->comandoPendiente, ev->data, len);
      self->comandoPendiente[len] = '\0';
      self->hayComando = true;
      portEXIT_CRITICAL(&self->mux);
      break;
    }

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
      construirTopicos();
      esp_mqtt_client_config_t cfg = {};
      cfg.broker.address.hostname = MQTT_HOST;
      cfg.broker.address.transport = MQTT_TRANSPORT_OVER_SSL;
      cfg.broker.address.port = static_cast<uint32_t>(MQTT_PUERTO);
      cfg.broker.verification.certificate = MQTT_CA_CERT;
      cfg.credentials.username = MQTT_USUARIO;
      cfg.credentials.authentication.password = MQTT_CLAVE;
      cfg.session.keepalive = 15;
      cfg.session.last_will.topic = topicoDisponibilidad;
      cfg.session.last_will.msg = "offline";
      cfg.session.last_will.msg_len = static_cast<int>(std::strlen("offline"));
      cfg.session.last_will.qos = 1;
      cfg.session.last_will.retain = 1;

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
      Serial.print("MQTT: suscripto a ");
      Serial.println(topicoComando);
      publicarDisponibilidadOnline();
      Serial.print("MQTT: disponibilidad online en ");
      Serial.println(topicoDisponibilidad);
      publicarEstadoActual();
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

  void notificarEstado(EstadoSemaforo estado, bool modoAuto) override {
    ultimoEstado = estado;
    ultimoModoAuto = modoAuto;
    publicarEstadoActual();
  }

  void notificarMensaje(const char *mensaje) override {
    if (!conectado || cliente == nullptr || mensaje == nullptr) return;
    esp_mqtt_client_publish(cliente, topicoRespuesta, mensaje, 0, 1, 0);
  }

  void tick(bool wifiStaConectado) {
    if (wifiStaConectado) {
      iniciarCliente();
    } else {
      detenerCliente();
    }
    procesarEventosSerial();
  }
};
