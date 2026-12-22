#include "semaforo_controlador.h"

SemaforoControlador::SemaforoControlador(IHardwareSemaforo &hardware,
                                         SemaforoLogica &logicaSemaforo,
                                         unsigned long debounceMs,
                                         ICanalComandos *canalComandos,
                                         IAlmacenConfig *almacenConfig)
    : hw(hardware), logica(logicaSemaforo), boton(debounceMs),
      canal(canalComandos), almacen(almacenConfig), longClickPendiente(false) {}

void SemaforoControlador::aplicarEstadoActual() {
  EstadoSemaforo est = logica.obtenerEstado();
  hw.escribirLeds(est == ROJO, est == AMARILLO, est == VERDE);
  hw.imprimirEstado(logica.obtenerNombreEstado());
  if (canal != nullptr) canal->notificarEstado(est, logica.esModoAuto());
}

void SemaforoControlador::guardarConfigSiCorresponde(bool huboAccionExplicita) {
  if (!huboAccionExplicita || almacen == nullptr) return;
  logica.exportarConfiguracion(configActual);
  almacen->guardar(configActual);
}

void SemaforoControlador::iniciar() {
  if (almacen != nullptr) {
    almacen->cargar(configActual);
    logica.aplicarConfiguracion(configActual);
  }
  aplicarEstadoActual();
}

bool SemaforoControlador::consumirLongClick() {
  if (!longClickPendiente) return false;
  longClickPendiente = false;
  return true;
}

void SemaforoControlador::tick() {
  // 1. Leer entradas del hardware y canal externo
  int lectura = hw.leerBoton();
  unsigned long ahoraMs = hw.tiempoActualMs();
  char cmdBuffer[48] = {0};
  bool hayCmdExterno = false;
  if (canal != nullptr) {
    hayCmdExterno = canal->leerComando(cmdBuffer, sizeof(cmdBuffer));
  }

  // 2. Actualizar entradas y lógica de estados
  bool modoAutoAntes = logica.esModoAuto();
  bool huboCambioColor = false;
  bool huboAccionExplicita = false;

  EventoBoton evento = boton.actualizar(lectura, ahoraMs);
  switch (evento) {
  case EventoBoton::CLICK_SIMPLE: {
    ComandoSemaforo cmd;
    if (logica.esModoAuto()) {
      cmd.tipo = TipoComando::MODO_AUTO;
      cmd.modoAuto = false;
    } else {
      cmd.tipo = TipoComando::SIGUIENTE;
    }
    huboCambioColor = logica.ejecutarComando(cmd, ahoraMs);
    huboAccionExplicita = true;
    break;
  }
  case EventoBoton::DOBLE_CLICK: {
    ComandoSemaforo cmd;
    cmd.tipo = TipoComando::MODO_AUTO;
    cmd.modoAuto = true;
    huboCambioColor = logica.ejecutarComando(cmd, ahoraMs);
    huboAccionExplicita = true;
    break;
  }
  case EventoBoton::LONG_CLICK:
    longClickPendiente = true;
    break;
  case EventoBoton::NINGUNO:
    break;
  }

  if (hayCmdExterno) {
    ComandoSemaforo cmd = parsearComando(cmdBuffer);
    if (cmd.tipo != TipoComando::INVALIDO) {
      huboAccionExplicita = true;
      bool cambioPorCmd = logica.ejecutarComando(cmd, ahoraMs);
      if (cambioPorCmd) huboCambioColor = true;
    }
  }

  if (!huboCambioColor) {
    huboCambioColor = logica.actualizar(ahoraMs);
  }

  // 3. Aplicar salidas al hardware, notificar y persistir si corresponde
  guardarConfigSiCorresponde(huboAccionExplicita);

  if (huboCambioColor) {
    aplicarEstadoActual();
    return;
  }

  if (canal != nullptr && modoAutoAntes != logica.esModoAuto()) {
    canal->notificarEstado(logica.obtenerEstado(), logica.esModoAuto());
  }
}
