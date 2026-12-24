#pragma once

#include "semaforo_estado.h"
#include <cstring>

struct ConfigSemaforo {
  char ssid[33] = {0};
  char password[65] = {0};
  unsigned long tiempoRojoMs = 1500;
  unsigned long tiempoAmarilloMs = 1000;
  unsigned long tiempoVerdeMs = 1500;
  bool modoAuto = false;
  EstadoSemaforo estado = EstadoSemaforo::ROJO;

  bool tieneWifi() const { return ssid[0] != '\0'; }

  bool esValida() const {
    if (tiempoRojoMs == 0 || tiempoAmarilloMs == 0 || tiempoVerdeMs == 0) {
      return false;
    }
    return estado == EstadoSemaforo::ROJO ||
           estado == EstadoSemaforo::AMARILLO ||
           estado == EstadoSemaforo::VERDE ||
           estado == EstadoSemaforo::NOCTURNO;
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

