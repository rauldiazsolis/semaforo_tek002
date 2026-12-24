#pragma once

#include "semaforo_config.h"
#include "semaforo_hardware.h"
#include "semaforo_logica.h"

class SemaforoControlador {
private:
  IHardwareSemaforo &hw;
  SemaforoLogica &logica;

  void aplicarLeds();
  void aplicarEstadoActual();

public:
  SemaforoControlador(IHardwareSemaforo &hardware,
                      SemaforoLogica &logicaSemaforo);

  void iniciar();
  bool tick();
  bool ejecutarComando(const ComandoSemaforo &cmd);

  void aplicarConfiguracion(const ConfigSemaforo &cfg);
  void exportarConfiguracion(ConfigSemaforo &cfg) const;
  EstadoSemaforo obtenerEstado() const;
  bool esModoAuto() const;
};
