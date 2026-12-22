#pragma once

class BotonDebounce {
private:
  int estadoEstable;
  int ultimaLectura;
  unsigned long ultimoCambioMs;
  unsigned long tiempoDebounceMs;

public:
  BotonDebounce(unsigned long debounceMs = 50)
      : estadoEstable(1), ultimaLectura(1), ultimoCambioMs(0),
        tiempoDebounceMs(debounceMs) {}

  // Procesa la lectura del pin (0 = presionado/LOW, 1 = suelto/HIGH).
  // Devuelve true solo en el flanco descendente válido tras superar el debounce.
  bool actualizar(int lecturaPin, unsigned long tiempoActualMs) {
    if (lecturaPin != ultimaLectura) {
      ultimoCambioMs = tiempoActualMs;
    }
    ultimaLectura = lecturaPin;

    if ((tiempoActualMs - ultimoCambioMs) <= tiempoDebounceMs) return false;
    if (lecturaPin == estadoEstable) return false;

    estadoEstable = lecturaPin;
    return estadoEstable == 0;
  }
};

