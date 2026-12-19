#include "semaforo_controlador.h"

SemaforoControlador::SemaforoControlador(IHardwareSemaforo &hardware,
                                         SemaforoLogica &logicaSemaforo)
    : hw(hardware), logica(logicaSemaforo) {}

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

  // 2. Actualizar la lógica de estados
  bool huboCambio = logica.actualizar(lectura, ahoraMs);

  // 3. Aplicar salidas al hardware si hubo transición
  if (huboCambio) {
    aplicarEstadoActual();
  }
}

