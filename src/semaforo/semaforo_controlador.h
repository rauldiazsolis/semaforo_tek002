#pragma once

#include "boton_debounce.h"
#include "semaforo_hardware.h"
#include "semaforo_logica.h"

class SemaforoControlador {
private:
  IHardwareSemaforo &hw;
  SemaforoLogica &logica;
  BotonDebounce boton;

  void aplicarEstadoActual();

public:
  SemaforoControlador(IHardwareSemaforo &hardware,
                      SemaforoLogica &logicaSemaforo,
                      unsigned long debounceMs = 50);

  void iniciar();
  void tick();
};
