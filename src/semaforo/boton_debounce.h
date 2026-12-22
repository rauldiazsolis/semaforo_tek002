#pragma once

enum class EventoBoton { NINGUNO = 0, CLICK_SIMPLE, DOBLE_CLICK };

class BotonDebounce {
private:
  int estadoEstable;
  int ultimaLectura;
  unsigned long ultimoCambioMs;
  unsigned long tiempoDebounceMs;

  unsigned long ventanaDobleClickMs;
  bool clickPendiente;
  unsigned long tiempoPrimerClickMs;

  bool detectarFlancoDescendente(int estadoLeido, unsigned long tiempoActualMs) {
    if (estadoLeido != ultimaLectura) {
      ultimoCambioMs = tiempoActualMs;
    }
    ultimaLectura = estadoLeido;

    if ((tiempoActualMs - ultimoCambioMs) <= tiempoDebounceMs) return false;
    if (estadoLeido == estadoEstable) return false;

    estadoEstable = estadoLeido;
    return estadoEstable == 0;
  }

public:
  BotonDebounce(unsigned long debounceMs = 25,
                unsigned long ventanaDobleClickMs = 220)
      : estadoEstable(1), ultimaLectura(1), ultimoCambioMs(0),
        tiempoDebounceMs(debounceMs), ventanaDobleClickMs(ventanaDobleClickMs),
        clickPendiente(false), tiempoPrimerClickMs(0) {}

  // Procesa el nivel eléctrico leído (0 = presionado/LOW, 1 = suelto/HIGH).
  // Devuelve CLICK_SIMPLE tras vencer la ventana de doble click, o DOBLE_CLICK
  // si llega una segunda pulsación válida dentro de esa ventana.
  EventoBoton actualizar(int estadoLeido, unsigned long tiempoActualMs) {
    bool flancoValido = detectarFlancoDescendente(estadoLeido, tiempoActualMs);

    if (flancoValido && ventanaDobleClickMs == 0) {
      return EventoBoton::CLICK_SIMPLE;
    }

    if (flancoValido && clickPendiente) {
      clickPendiente = false;
      return EventoBoton::DOBLE_CLICK;
    }

    if (flancoValido) {
      clickPendiente = true;
      tiempoPrimerClickMs = tiempoActualMs;
      return EventoBoton::NINGUNO;
    }

    if (clickPendiente &&
        (tiempoActualMs - tiempoPrimerClickMs) >= ventanaDobleClickMs) {
      clickPendiente = false;
      return EventoBoton::CLICK_SIMPLE;
    }

    return EventoBoton::NINGUNO;
  }
};
