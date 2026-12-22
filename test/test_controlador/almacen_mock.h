#pragma once

#include "semaforo/semaforo_config.h"

class AlmacenMock : public IAlmacenConfig {
public:
  ConfigSemaforo guardado;
  bool tieneDatosPrevios = false;
  int vecesCargado = 0;
  int vecesGuardado = 0;

  bool cargar(ConfigSemaforo &config) override {
    vecesCargado++;
    if (!tieneDatosPrevios) {
      config = ConfigSemaforo();
      return false;
    }
    config = guardado;
    return true;
  }

  bool guardar(const ConfigSemaforo &config) override {
    vecesGuardado++;
    guardado = config;
    tieneDatosPrevios = true;
    return true;
  }
};

