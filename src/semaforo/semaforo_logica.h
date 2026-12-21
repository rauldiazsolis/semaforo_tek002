#pragma once

#include "semaforo_estado.h"

class SemaforoLogica {
private:
  EstadoSemaforo estadoActual;
  int estadoBotonEstable;
  int ultimaLectura;
  unsigned long ultimoTiempoCambio;
  unsigned long tiempoDebounce;

public:
  SemaforoLogica(unsigned long debounceMs = 50);

  // Procesa la lectura del botón (0 = presionado/LOW, 1 = suelto/HIGH) y el
  // tiempo actual. Devuelve true si hubo un cambio de estado válido.
  bool actualizar(int lecturaBoton, unsigned long tiempoActualMs);

  EstadoSemaforo obtenerEstado() const;
  const char *obtenerNombreEstado() const;
};

