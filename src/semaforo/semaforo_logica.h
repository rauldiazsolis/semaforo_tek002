#pragma once

#include "semaforo_comando.h"
#include "semaforo_config.h"
#include "semaforo_estado.h"

class SemaforoLogica {
private:
  EstadoSemaforo estadoActual;
  bool modoAuto;
  unsigned long tiempoRojoMs;
  unsigned long tiempoAmarilloMs;
  unsigned long tiempoVerdeMs;
  unsigned long ultimoCambioEstadoMs;

  void avanzarEstado(unsigned long tiempoActualMs);

public:
  SemaforoLogica();

  // Avanza el ciclo si el modo automático está activo y se cumplió el tiempo.
  // Devuelve true si cambió el color del semáforo.
  bool actualizar(unsigned long tiempoActualMs);

  // Ejecuta un comando externo. Devuelve true si cambió el color del semáforo.
  bool ejecutarComando(const ComandoSemaforo &cmd, unsigned long tiempoActualMs);

  EstadoSemaforo obtenerEstado() const;
  const char *obtenerNombreEstado() const;
  bool esModoAuto() const;
  unsigned long obtenerTiempoEstadoMs(EstadoSemaforo estado) const;

  void aplicarConfiguracion(const ConfigSemaforo &cfg);
  void exportarConfiguracion(ConfigSemaforo &cfg) const;
};
