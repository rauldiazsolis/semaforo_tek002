#ifndef SEMAFORO_CONTROLADOR_H
#define SEMAFORO_CONTROLADOR_H

#include "hardware_semaforo.h"
#include "semaforo_logica.h"

class SemaforoControlador {
private:
  IHardwareSemaforo &hw;
  SemaforoLogica &logica;

  void aplicarEstadoActual();

public:
  SemaforoControlador(IHardwareSemaforo &hardware, SemaforoLogica &logicaSemaforo);

  void iniciar();
  void tick();
};

#endif

