#pragma once

#include "semaforo/semaforo_canal.h"
#include <cstring>

class CanalComandosMock : public ICanalComandos {
public:
  char comandoPendiente[48] = {0};
  bool hayPendiente = false;

  EstadoSemaforo ultimoEstadoNotificado = EstadoSemaforo::ROJO;
  bool ultimoModoAutoNotificado = false;
  int vecesNotificado = 0;

  char ultimoMensaje[512] = {0};
  int vecesMensajeNotificado = 0;

  void encolarComando(const char *cmd) {
    std::strncpy(comandoPendiente, cmd, sizeof(comandoPendiente) - 1);
    comandoPendiente[sizeof(comandoPendiente) - 1] = '\0';
    hayPendiente = true;
  }

  bool leerComando(char *buffer, std::size_t maxLen) override {
    if (!hayPendiente || buffer == nullptr || maxLen == 0) return false;
    std::strncpy(buffer, comandoPendiente, maxLen - 1);
    buffer[maxLen - 1] = '\0';
    hayPendiente = false;
    return true;
  }

  void notificarEstado(EstadoSemaforo estado, bool modoAuto) override {
    ultimoEstadoNotificado = estado;
    ultimoModoAutoNotificado = modoAuto;
    vecesNotificado++;
  }

  void notificarMensaje(const char *mensaje) override {
    if (mensaje == nullptr) return;
    std::strncpy(ultimoMensaje, mensaje, sizeof(ultimoMensaje) - 1);
    ultimoMensaje[sizeof(ultimoMensaje) - 1] = '\0';
    vecesMensajeNotificado++;
  }
};

