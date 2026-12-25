#pragma once

#include "app/identidad_dispositivo.h"
#include "esp32/mqtt_ca_cert.h"
#include "mqtt/ha_discovery.h"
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

  char host[65] = {0};
  uint16_t puerto = 8883;
  char usuario[33] = {0};
  char clave[65] = {0};
  char deviceId[24] = "semaforo";

  char topicoEstado[128] = {0};
  char topicoComando[128] = {0};
  char topicoRespuesta[128] = {0};
  char topicoDisponibilidad[128] = {0};

  bool tieneConfigValida() const {
    return host[0] != '\0' && usuario[0] != '\0' && puerto > 0;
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
    formatearTopicoMqtt(usuario, deviceId, "estado", topicoEstado,
                        sizeof(topicoEstado));
    formatearTopicoMqtt(usuario, deviceId, "comando", topicoComando,
                        sizeof(topicoComando));
    formatearTopicoMqtt(usuario, deviceId, "respuesta", topicoRespuesta,
                        sizeof(topicoRespuesta));
    formatearTopicoMqtt(usuario, deviceId, "disponibilidad",
                        topicoDisponibilidad, sizeof(topicoDisponibilidad));
  }

  void publicarDisponibilidadOnline() {
    if (!conectado || cliente == nullptr) return;
    esp_mqtt_client_publish(cliente, topicoDisponibilidad, "online", 0, 1, 1);
  }

  void publicarDiscoveryHA() {
    if (!conectado || cliente == nullptr) return;

    char topico[96];
    char payload[512];

    if (formatearTopicoDiscoveryHA("select", deviceId, "estado", topico,
                                   sizeof(topico)) &&
        construirDiscoveryEstadoJson(usuario, deviceId, payload,
                                     sizeof(payload))) {
      esp_mqtt_client_publish(cliente, topico, payload, 0, 1, 1);
    }

    if (formatearTopicoDiscoveryHA("switch", deviceId, "auto", topico,
                                   sizeof(topico)) &&
        construirDiscoveryAutoJson(usuario, deviceId, payload,
                                   sizeof(payload))) {
      esp_mqtt_client_publish(cliente, topico, payload, 0, 1, 1);
    }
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
        Serial.println(
            "MQTT: sin configurar. Envie MQTT:<host>,<puerto>,<usuario>,<clave>");
      }
      return;
    }

    if (cliente == nullptr) {
      construirTopicos();
      esp_mqtt_client_config_t cfg = {};
      cfg.broker.address.hostname = host;
      cfg.broker.address.transport = MQTT_TRANSPORT_OVER_SSL;
      cfg.broker.address.port = static_cast<uint32_t>(puerto);
      cfg.broker.verification.certificate = MQTT_CA_CERT;
      cfg.credentials.username = usuario;
      cfg.credentials.authentication.password = clave;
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
    Serial.print(host);
    Serial.print(":");
    Serial.print(puerto);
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

  void destruirCliente() {
    if (cliente == nullptr) return;
    if (iniciado) {
      esp_mqtt_client_stop(cliente);
    }
    esp_mqtt_client_destroy(cliente);
    cliente = nullptr;
    iniciado = false;
    conectado = false;
    evConectado = false;
    evDesconectado = false;
    evError = false;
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
      publicarDiscoveryHA();
      Serial.println("MQTT: discovery Home Assistant publicado");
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
  const char *obtenerUsuario() const { return usuario; }

  void establecerDeviceId(const char *id) {
    if (id == nullptr || id[0] == '\0') return;
    std::strncpy(deviceId, id, sizeof(deviceId) - 1);
    deviceId[sizeof(deviceId) - 1] = '\0';
  }

  void configurar(const char *nuevoHost, uint16_t nuevoPuerto,
                  const char *nuevoUsuario, const char *nuevaClave) {
    destruirCliente();
    avisoSinConfig = false;
    if (nuevoHost == nullptr) {
      host[0] = '\0';
    } else {
      std::strncpy(host, nuevoHost, sizeof(host) - 1);
      host[sizeof(host) - 1] = '\0';
    }
    puerto = nuevoPuerto;
    if (nuevoUsuario == nullptr) {
      usuario[0] = '\0';
    } else {
      std::strncpy(usuario, nuevoUsuario, sizeof(usuario) - 1);
      usuario[sizeof(usuario) - 1] = '\0';
    }
    if (nuevaClave == nullptr) {
      clave[0] = '\0';
    } else {
      std::strncpy(clave, nuevaClave, sizeof(clave) - 1);
      clave[sizeof(clave) - 1] = '\0';
    }
  }

  void limpiarConfig() {
    destruirCliente();
    avisoSinConfig = false;
    host[0] = '\0';
    puerto = 8883;
    usuario[0] = '\0';
    clave[0] = '\0';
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
