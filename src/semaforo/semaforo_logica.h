#pragma once

#include "semaforo_comando.h"
#include "semaforo_estado.h"

class SemaforoLogica {
private:
  EstadoSemaforo estadoActual;
  int estadoBotonEstable;
  int ultimaLectura;
  unsigned long ultimoTiempoCambio;
  unsigned long tiempoDebounce;

  bool modoAuto;
  unsigned long tiempoRojoMs;
  unsigned long tiempoAmarilloMs;
  unsigned long tiempoVerdeMs;
  unsigned long ultimoCambioEstadoMs;

  void avanzarEstado(unsigned long tiempoActualMs);

public:
  SemaforoLogica(unsigned long debounceMs = 50);

  // Procesa la lectura del botón (0 = presionado/LOW, 1 = suelto/HIGH) y el
  // tiempo actual (incluye el avance en modo automático).
  // Devuelve true si hubo un cambio de color válido.
  bool actualizar(int lecturaBoton, unsigned long tiempoActualMs);

  // Ejecuta un comando externo. Devuelve true si cambió el color del semáforo.
  bool ejecutarComando(const ComandoSemaforo &cmd, unsigned long tiempoActualMs);

  EstadoSemaforo obtenerEstado() const;
  const char *obtenerNombreEstado() const;
  bool esModoAuto() const;
  unsigned long obtenerTiempoEstadoMs(EstadoSemaforo estado) const;
};
