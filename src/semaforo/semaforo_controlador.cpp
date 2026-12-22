#include "semaforo_controlador.h"

SemaforoControlador::SemaforoControlador(IHardwareSemaforo &hardware,
                                         SemaforoLogica &logicaSemaforo,
                                         unsigned long debounceMs,
                                         ICanalComandos *canalComandos)
    : hw(hardware), logica(logicaSemaforo), boton(debounceMs),
      canal(canalComandos) {}

void SemaforoControlador::aplicarEstadoActual() {
  EstadoSemaforo est = logica.obtenerEstado();
  hw.escribirLeds(est == ROJO, est == AMARILLO, est == VERDE);
  hw.imprimirEstado(logica.obtenerNombreEstado());
  if (canal != nullptr) canal->notificarEstado(est, logica.esModoAuto());
}

void SemaforoControlador::iniciar() { aplicarEstadoActual(); }

void SemaforoControlador::tick() {
  // 1. Leer entradas del hardware y canal externo
  int lectura = hw.leerBoton();
  unsigned long ahoraMs = hw.tiempoActualMs();
  char cmdBuffer[48] = {0};
  bool hayCmdExterno =
      (canal != nullptr) && canal->leerComando(cmdBuffer, sizeof(cmdBuffer));

  // 2. Actualizar entradas y lógica de estados
  bool modoAutoAntes = logica.esModoAuto();
  bool huboCambioColor = false;

  EventoBoton evento = boton.actualizar(lectura, ahoraMs);
  if (evento == EventoBoton::CLICK_SIMPLE) {
    ComandoSemaforo cmd;
    cmd.tipo = TipoComando::SIGUIENTE;
    huboCambioColor = logica.ejecutarComando(cmd, ahoraMs);
  } else if (evento == EventoBoton::DOBLE_CLICK) {
    ComandoSemaforo cmd;
    cmd.tipo = TipoComando::MODO_AUTO;
    cmd.modoAuto = true;
    huboCambioColor = logica.ejecutarComando(cmd, ahoraMs);
  }

  if (hayCmdExterno) {
    ComandoSemaforo cmd = parsearComando(cmdBuffer);
    if (logica.ejecutarComando(cmd, ahoraMs)) huboCambioColor = true;
  }

  if (!huboCambioColor && logica.actualizar(ahoraMs)) {
    huboCambioColor = true;
  }

  // 3. Aplicar salidas al hardware y notificar al canal si hubo cambios
  if (huboCambioColor) {
    aplicarEstadoActual();
    return;
  }

  if (canal != nullptr && modoAutoAntes != logica.esModoAuto()) {
    canal->notificarEstado(logica.obtenerEstado(), logica.esModoAuto());
  }
}
