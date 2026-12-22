#pragma once

#include "semaforo_canal.h"
#include <cstddef>

class CanalMultiplexor : public ICanalComandos {
public:
  static constexpr std::size_t MAX_CANALES = 4;

private:
  ICanalComandos *canales[MAX_CANALES] = {nullptr};
  std::size_t cantidad = 0;

public:
  bool agregar(ICanalComandos *canal) {
    if (canal == nullptr || cantidad >= MAX_CANALES) return false;
    canales[cantidad] = canal;
    cantidad++;
    return true;
  }

  bool leerComando(char *buffer, std::size_t maxLen) override {
    if (buffer == nullptr || maxLen == 0) return false;

    for (std::size_t i = 0; i < cantidad; ++i) {
      bool leido = canales[i]->leerComando(buffer, maxLen);
      if (leido) return true;
    }
    return false;
  }

  void notificarEstado(EstadoSemaforo estado, bool modoAuto) override {
    for (std::size_t i = 0; i < cantidad; ++i) {
      canales[i]->notificarEstado(estado, modoAuto);
    }
  }
};

