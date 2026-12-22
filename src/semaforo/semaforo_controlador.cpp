#include "semaforo_controlador.h"

SemaforoControlador::SemaforoControlador(IHardwareSemaforo &hardware,
                                         SemaforoLogica &logicaSemaforo,
                                         unsigned long debounceMs)
    : hw(hardware), logica(logicaSemaforo), boton(debounceMs) {}

void SemaforoControlador::aplicarEstadoActual() {
  EstadoSemaforo est = logica.obtenerEstado();
  hw.escribirLeds(est == ROJO, est == AMARILLO, est == VERDE);
  hw.imprimirEstado(logica.obtenerNombreEstado());
}

void SemaforoControlador::iniciar() { aplicarEstadoActual(); }

void SemaforoControlador::tick() {
  // 1. Leer entradas del hardware
  int lectura = hw.leerBoton();
  unsigned long ahoraMs = hw.tiempoActualMs();

  // 2. Actualizar entradas y lógica de estados
  EventoBoton evento = boton.actualizar(lectura, ahoraMs);
  bool huboCambio = false;

  if (evento == EventoBoton::CLICK_SIMPLE) {
    ComandoSemaforo cmd;
    cmd.tipo = TipoComando::SIGUIENTE;
    huboCambio = logica.ejecutarComando(cmd, ahoraMs);
  } else if (evento == EventoBoton::DOBLE_CLICK) {
    ComandoSemaforo cmd;
    cmd.tipo = TipoComando::MODO_AUTO;
    cmd.modoAuto = true;
    huboCambio = logica.ejecutarComando(cmd, ahoraMs);
  } else {
    huboCambio = logica.actualizar(ahoraMs);
  }

  // 3. Aplicar salidas al hardware si hubo transición
  if (huboCambio) {
    aplicarEstadoActual();
  }
}
