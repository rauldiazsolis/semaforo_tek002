#pragma once

#include "semaforo_estado.h"
#include <cstdint>
#include <cstring>

struct ConfigSemaforo {
  char ssid[33] = {0};
  char password[65] = {0};
  char mqttHost[65] = {0};
  uint16_t mqttPuerto = 8883;
  char mqttUsuario[33] = {0};
  char mqttClave[65] = {0};
  char webUsuario[33] = {0};
  char webClave[65] = {0};
  unsigned long tiempoRojoMs = 1500;
  unsigned long tiempoAmarilloMs = 1000;
  unsigned long tiempoVerdeMs = 1500;
  bool modoAuto = false;
  EstadoSemaforo estado = EstadoSemaforo::ROJO;

  bool tieneWifi() const { return ssid[0] != '\0'; }
  bool tieneMqtt() const {
    return mqttHost[0] != '\0' && mqttUsuario[0] != '\0' && mqttPuerto > 0;
  }
  bool tieneWebAuth() const {
    return webUsuario[0] != '\0' && webClave[0] != '\0';
  }

  bool esValida() const {
    if (tiempoRojoMs == 0 || tiempoAmarilloMs == 0 || tiempoVerdeMs == 0) {
      return false;
    }
    if (mqttHost[0] != '\0' && mqttPuerto == 0) return false;
    return estado == EstadoSemaforo::ROJO ||
           estado == EstadoSemaforo::AMARILLO ||
           estado == EstadoSemaforo::VERDE ||
           estado == EstadoSemaforo::NOCTURNO;
  }

  void establecerMqtt(const char *host, uint16_t puerto, const char *usuario,
                      const char *clave) {
    if (host == nullptr) {
      mqttHost[0] = '\0';
    } else {
      std::strncpy(mqttHost, host, sizeof(mqttHost) - 1);
      mqttHost[sizeof(mqttHost) - 1] = '\0';
    }
    mqttPuerto = puerto;
    if (usuario == nullptr) {
      mqttUsuario[0] = '\0';
    } else {
      std::strncpy(mqttUsuario, usuario, sizeof(mqttUsuario) - 1);
      mqttUsuario[sizeof(mqttUsuario) - 1] = '\0';
    }
    if (clave == nullptr) {
      mqttClave[0] = '\0';
    } else {
      std::strncpy(mqttClave, clave, sizeof(mqttClave) - 1);
      mqttClave[sizeof(mqttClave) - 1] = '\0';
    }
  }

  void limpiarMqtt() {
    mqttHost[0] = '\0';
    mqttPuerto = 8883;
    mqttUsuario[0] = '\0';
    mqttClave[0] = '\0';
  }

  void establecerWebAuth(const char *usuario, const char *clave) {
    if (usuario == nullptr) {
      webUsuario[0] = '\0';
    } else {
      std::strncpy(webUsuario, usuario, sizeof(webUsuario) - 1);
      webUsuario[sizeof(webUsuario) - 1] = '\0';
    }
    if (clave == nullptr) {
      webClave[0] = '\0';
    } else {
      std::strncpy(webClave, clave, sizeof(webClave) - 1);
      webClave[sizeof(webClave) - 1] = '\0';
    }
  }

  void limpiarWebAuth() {
    webUsuario[0] = '\0';
    webClave[0] = '\0';
  }

  void establecerWifi(const char *nuevoSsid, const char *nuevaPass) {
    if (nuevoSsid == nullptr) {
      ssid[0] = '\0';
    } else {
      std::strncpy(ssid, nuevoSsid, sizeof(ssid) - 1);
      ssid[sizeof(ssid) - 1] = '\0';
    }

    if (nuevaPass == nullptr) {
      password[0] = '\0';
    } else {
      std::strncpy(password, nuevaPass, sizeof(password) - 1);
      password[sizeof(password) - 1] = '\0';
    }
  }
};

class IAlmacenConfig {
public:
  virtual ~IAlmacenConfig() = default;

  // Carga la configuración guardada en `config`.
  // Devuelve true si existía configuración previa; false si usó defaults.
  virtual bool cargar(ConfigSemaforo &config) = 0;

  // Persiste `config` en almacenamiento no volátil.
  virtual bool guardar(const ConfigSemaforo &config) = 0;
};

