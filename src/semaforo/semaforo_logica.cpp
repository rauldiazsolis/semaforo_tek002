#include "semaforo_logica.h"

SemaforoLogica::SemaforoLogica(unsigned long debounceMs)
    : estadoActual(ROJO), estadoBotonEstable(1), // HIGH en reposo
      ultimaLectura(1), ultimoTiempoCambio(0), tiempoDebounce(debounceMs) {}

bool SemaforoLogica::actualizar(int lecturaBoton,
                                unsigned long tiempoActualMs) {
  bool huboCambio = false;

  if (lecturaBoton != ultimaLectura) {
    ultimoTiempoCambio = tiempoActualMs;
  }

  if ((tiempoActualMs - ultimoTiempoCambio) > tiempoDebounce) {
    if (lecturaBoton != estadoBotonEstable) {
      estadoBotonEstable = lecturaBoton;

      // Flanco descendente válido (presionado = 0 / LOW)
      if (estadoBotonEstable == 0) {
        estadoActual = static_cast<EstadoSemaforo>((estadoActual + 1) % 3);
        huboCambio = true;
      }
    }
  }

  ultimaLectura = lecturaBoton;
  return huboCambio;
}

EstadoSemaforo SemaforoLogica::obtenerEstado() const { return estadoActual; }

const char *SemaforoLogica::obtenerNombreEstado() const {
  switch (estadoActual) {
  case ROJO:
    return "ROJO (Detenerse)";
  case AMARILLO:
    return "AMARILLO (Precaucion)";
  case VERDE:
    return "VERDE (Avanzar)";
  default:
    return "DESCONOCIDO";
  }
}

