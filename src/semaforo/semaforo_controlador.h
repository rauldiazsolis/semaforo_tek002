#pragma once

#include "entrada/boton.h"
#include "semaforo_canal.h"
#include "semaforo_config.h"
#include "semaforo_hardware.h"
#include "semaforo_logica.h"

class SemaforoControlador {
private:
  IHardwareSemaforo &hw;
  SemaforoLogica &logica;
  Boton boton;
  ICanalComandos *canal;
  IAlmacenConfig *almacen;
  ConfigSemaforo configActual;
  bool longClickPendiente;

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
  bool consumirLongClick();
};
