#pragma once

#include "boton_debounce.h"
#include "semaforo_canal.h"
#include "semaforo_hardware.h"
#include "semaforo_logica.h"

class SemaforoControlador {
private:
  IHardwareSemaforo &hw;
  SemaforoLogica &logica;
  BotonDebounce boton;
  ICanalComandos *canal;

  void aplicarEstadoActual();

public:
  SemaforoControlador(IHardwareSemaforo &hardware,
                      SemaforoLogica &logicaSemaforo,
                      unsigned long debounceMs = 25,
                      ICanalComandos *canalComandos = nullptr);

  void iniciar();
  void tick();
};
