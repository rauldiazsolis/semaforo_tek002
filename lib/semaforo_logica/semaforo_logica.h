#ifndef SEMAFORO_LOGICA_H
#define SEMAFORO_LOGICA_H

enum EstadoSemaforo { ROJO = 0, AMARILLO = 1, VERDE = 2 };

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
  // tiempo actual Devuelve true si hubo un cambio de estado válido
  bool actualizar(int lecturaBoton, unsigned long tiempoActualMs);

  EstadoSemaforo obtenerEstado() const;
  const char *obtenerNombreEstado() const;
};

#endif
