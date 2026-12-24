#pragma once

#include "semaforo_comando.h"
#include "semaforo_config.h"
#include "semaforo_estado.h"

class SemaforoLogica {
public:
  static constexpr unsigned long PERIODO_NOCTURNO_MS = 500;

private:
  EstadoSemaforo estadoActual;
  bool modoAuto;
  bool destelloEncendido;
  uint8_t brilloPct;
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

  // Alterna el destello amarillo en modo NOCTURNO sin cambiar el estado lógico.
  // Devuelve true cuando corresponde actualizar las salidas LED físicas.
  bool actualizarDestello(unsigned long tiempoActualMs);

  // Ejecuta un comando externo. Devuelve true si cambió el color del semáforo.
  bool ejecutarComando(const ComandoSemaforo &cmd, unsigned long tiempoActualMs);

  EstadoSemaforo obtenerEstado() const;
  const char *obtenerNombreEstado() const;
  bool esModoAuto() const;
  bool amarilloEncendido() const;
  uint8_t obtenerBrilloPct() const;
  unsigned long obtenerTiempoEstadoMs(EstadoSemaforo estado) const;

  void aplicarConfiguracion(const ConfigSemaforo &cfg);
  void exportarConfiguracion(ConfigSemaforo &cfg) const;
};
