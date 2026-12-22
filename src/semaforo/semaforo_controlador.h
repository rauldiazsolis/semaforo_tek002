#pragma once

#include "boton_debounce.h"
#include "semaforo_canal.h"
#include "semaforo_config.h"
#include "semaforo_hardware.h"
#include "semaforo_logica.h"

class SemaforoControlador {
private:
  IHardwareSemaforo &hw;
  SemaforoLogica &logica;
  BotonDebounce boton;
  ICanalComandos *canal;
  IAlmacenConfig *almacen;
  ConfigSemaforo configActual;

  void aplicarEstadoActual();
  void guardarConfigSiCorresponde(bool huboAccionExplicita);

public:
  SemaforoControlador(IHardwareSemaforo &hardware,
                      SemaforoLogica &logicaSemaforo,
                      unsigned long debounceMs = 25,
                      ICanalComandos *canalComandos = nullptr,
                      IAlmacenConfig *almacenConfig = nullptr);

  void iniciar();
  void tick();
};
