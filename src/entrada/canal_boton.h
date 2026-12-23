#pragma once

#include "entrada/boton.h"
#include "semaforo/semaforo_canal.h"
#include "semaforo/semaforo_hardware.h"
#include <cstddef>
#include <cstring>

class CanalBoton : public ICanalComandos {
private:
  IHardwareSemaforo &hw;
  Boton boton;
  bool modoAutoActual = false;
  bool longClickPendiente = false;

  static void copiarComando(char *buffer, std::size_t maxLen, const char *cmd) {
    std::strncpy(buffer, cmd, maxLen - 1);
    buffer[maxLen - 1] = '\0';
  }

public:
  CanalBoton(IHardwareSemaforo &hardware, unsigned long debounceMs = 25,
             unsigned long ventanaDobleClickMs = 300,
             unsigned long tiempoLongClickMs = 3000)
      : hw(hardware),
        boton(debounceMs, ventanaDobleClickMs, tiempoLongClickMs) {}

  bool leerComando(char *buffer, std::size_t maxLen) override {
    if (buffer == nullptr || maxLen == 0) return false;

    int lectura = hw.leerBoton();
    unsigned long ahoraMs = hw.tiempoActualMs();
    EventoBoton evento = boton.actualizar(lectura, ahoraMs);

    switch (evento) {
    case EventoBoton::CLICK_SIMPLE:
      copiarComando(buffer, maxLen, modoAutoActual ? "AUTO:0" : "NEXT");
      return true;

    case EventoBoton::DOBLE_CLICK:
      copiarComando(buffer, maxLen, "AUTO:1");
      return true;

    case EventoBoton::LONG_CLICK:
      longClickPendiente = true;
      return false;

    case EventoBoton::NINGUNO:
      return false;
    }
    return false;
  }

  void notificarEstado(EstadoSemaforo estado, bool modoAuto) override {
    (void)estado;
    modoAutoActual = modoAuto;
  }

  bool consumirLongClick() {
    if (!longClickPendiente) return false;
    longClickPendiente = false;
    return true;
  }
};

