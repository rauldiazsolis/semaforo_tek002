#pragma once

#include <cstdint>

enum class EventoBoton : uint8_t {
  NINGUNO = 0,
  CLICK_SIMPLE,
  DOBLE_CLICK,
  LONG_CLICK
};

class Boton {
private:
  int estadoEstable;
  int ultimaLectura;
  unsigned long ultimoCambioMs;
  unsigned long tiempoDebounceMs;

  unsigned long ventanaDobleClickMs;
  bool clickPendiente;
  unsigned long tiempoPrimerClickMs;

  unsigned long tiempoLongClickMs;
  unsigned long tiempoInicioPresionMs;
  bool longClickEmitido;

  bool actualizarNivelEstable(int estadoLeido, unsigned long tiempoActualMs) {
    if (estadoLeido != ultimaLectura) {
      ultimoCambioMs = tiempoActualMs;
    }
    ultimaLectura = estadoLeido;

    if ((tiempoActualMs - ultimoCambioMs) <= tiempoDebounceMs) return false;
    if (estadoLeido == estadoEstable) return false;

    estadoEstable = estadoLeido;
    return true;
  }

public:
  Boton(unsigned long debounceMs = 25, unsigned long ventanaDobleClickMs = 220,
        unsigned long tiempoLongClickMs = 3000)
      : estadoEstable(1), ultimaLectura(1), ultimoCambioMs(0),
        tiempoDebounceMs(debounceMs), ventanaDobleClickMs(ventanaDobleClickMs),
        clickPendiente(false), tiempoPrimerClickMs(0),
        tiempoLongClickMs(tiempoLongClickMs), tiempoInicioPresionMs(0),
        longClickEmitido(false) {}

  // Procesa el nivel eléctrico leído (0 = presionado/LOW, 1 = suelto/HIGH).
  // Emite LONG_CLICK al mantener presionado >= tiempoLongClickMs.
  // Evalúa CLICK_SIMPLE y DOBLE_CLICK al soltar (flanco ascendente).
  EventoBoton actualizar(int estadoLeido, unsigned long tiempoActualMs) {
    bool cambioEstable = actualizarNivelEstable(estadoLeido, tiempoActualMs);

    if (cambioEstable && estadoEstable == 0) {
      tiempoInicioPresionMs = tiempoActualMs;
      longClickEmitido = false;
      return EventoBoton::NINGUNO;
    }

    if (cambioEstable && estadoEstable == 1) {
      if (longClickEmitido) {
        longClickEmitido = false;
        return EventoBoton::NINGUNO;
      }
      if (ventanaDobleClickMs == 0) return EventoBoton::CLICK_SIMPLE;
      if (clickPendiente) {
        clickPendiente = false;
        return EventoBoton::DOBLE_CLICK;
      }
      clickPendiente = true;
      tiempoPrimerClickMs = tiempoActualMs;
      return EventoBoton::NINGUNO;
    }

    if (estadoEstable == 0 && !longClickEmitido && tiempoLongClickMs > 0) {
      unsigned long duracionPresion = tiempoActualMs - tiempoInicioPresionMs;
      if (duracionPresion >= tiempoLongClickMs) {
        longClickEmitido = true;
        clickPendiente = false;
        return EventoBoton::LONG_CLICK;
      }
    }

    if (clickPendiente &&
        (tiempoActualMs - tiempoPrimerClickMs) >= ventanaDobleClickMs) {
      clickPendiente = false;
      return EventoBoton::CLICK_SIMPLE;
    }

    return EventoBoton::NINGUNO;
  }
};

