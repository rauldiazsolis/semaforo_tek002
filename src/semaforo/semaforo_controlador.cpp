#include "semaforo_controlador.h"

SemaforoControlador::SemaforoControlador(IHardwareSemaforo &hardware,
                                         SemaforoLogica &logicaSemaforo)
    : hw(hardware), logica(logicaSemaforo) {}

void SemaforoControlador::aplicarLeds() {
  EstadoSemaforo est = logica.obtenerEstado();
  hw.escribirLeds(est == EstadoSemaforo::ROJO, logica.amarilloEncendido(),
                  est == EstadoSemaforo::VERDE);
}

void SemaforoControlador::aplicarEstadoActual() {
  aplicarLeds();
  hw.imprimirEstado(logica.obtenerNombreEstado());
}

void SemaforoControlador::iniciar() { aplicarEstadoActual(); }

bool SemaforoControlador::tick() {
  unsigned long ahoraMs = hw.tiempoActualMs();
  bool huboCambio = logica.actualizar(ahoraMs);
  if (huboCambio) {
    aplicarEstadoActual();
    return true;
  }
  if (logica.actualizarDestello(ahoraMs)) {
    aplicarLeds();
  }
  return false;
}

bool SemaforoControlador::ejecutarComando(const ComandoSemaforo &cmd) {
  unsigned long ahoraMs = hw.tiempoActualMs();
  bool huboCambio = logica.ejecutarComando(cmd, ahoraMs);
  if (cmd.tipo == TipoComando::CONFIGURAR_BRILLO) {
    hw.configurarBrillo(logica.obtenerBrilloPct());
    aplicarLeds();
    return false;
  }
  if (huboCambio) {
    aplicarEstadoActual();
  }
  return huboCambio;
}

void SemaforoControlador::aplicarConfiguracion(const ConfigSemaforo &cfg) {
  logica.aplicarConfiguracion(cfg);
}

void SemaforoControlador::exportarConfiguracion(ConfigSemaforo &cfg) const {
  logica.exportarConfiguracion(cfg);
}

EstadoSemaforo SemaforoControlador::obtenerEstado() const {
  return logica.obtenerEstado();
}

bool SemaforoControlador::esModoAuto() const { return logica.esModoAuto(); }
