#include "semaforo_logica.h"

SemaforoLogica::SemaforoLogica()
    : estadoActual(ROJO), modoAuto(false), tiempoRojoMs(1500),
      tiempoAmarilloMs(1000), tiempoVerdeMs(1500), ultimoCambioEstadoMs(0) {}

void SemaforoLogica::avanzarEstado(unsigned long tiempoActualMs) {
  estadoActual = static_cast<EstadoSemaforo>((estadoActual + 1) % 3);
  ultimoCambioEstadoMs = tiempoActualMs;
}

bool SemaforoLogica::actualizar(unsigned long tiempoActualMs) {
  if (!modoAuto) return false;

  unsigned long duracionMs = obtenerTiempoEstadoMs(estadoActual);
  if ((tiempoActualMs - ultimoCambioEstadoMs) < duracionMs) return false;

  avanzarEstado(tiempoActualMs);
  return true;
}

bool SemaforoLogica::ejecutarComando(const ComandoSemaforo &cmd,
                                     unsigned long tiempoActualMs) {
  switch (cmd.tipo) {
  case TipoComando::SIGUIENTE:
    modoAuto = false;
    avanzarEstado(tiempoActualMs);
    return true;

  case TipoComando::FIJAR_ESTADO:
    modoAuto = false;
    if (cmd.estado == estadoActual) return false;
    estadoActual = cmd.estado;
    ultimoCambioEstadoMs = tiempoActualMs;
    return true;

  case TipoComando::MODO_AUTO:
    modoAuto = cmd.modoAuto;
    ultimoCambioEstadoMs = tiempoActualMs;
    return false;

  case TipoComando::CONFIGURAR_TIEMPOS:
    tiempoRojoMs = cmd.tiempoRojoMs;
    tiempoAmarilloMs = cmd.tiempoAmarilloMs;
    tiempoVerdeMs = cmd.tiempoVerdeMs;
    return false;

  case TipoComando::INVALIDO:
  default:
    return false;
  }
}

EstadoSemaforo SemaforoLogica::obtenerEstado() const { return estadoActual; }

const char *SemaforoLogica::obtenerNombreEstado() const {
  switch (estadoActual) {
  case ROJO:
    return "ROJO (Detenerse)";
  case AMARILLO:
    return "AMARILLO (Precaucion)";
  case VERDE:
    return "VERDE (Avanzar)";
  default:
    return "DESCONOCIDO";
  }
}

bool SemaforoLogica::esModoAuto() const { return modoAuto; }

unsigned long
SemaforoLogica::obtenerTiempoEstadoMs(EstadoSemaforo estado) const {
  switch (estado) {
  case ROJO:
    return tiempoRojoMs;
  case AMARILLO:
    return tiempoAmarilloMs;
  case VERDE:
    return tiempoVerdeMs;
  default:
    return tiempoRojoMs;
  }
}

void SemaforoLogica::aplicarConfiguracion(const ConfigSemaforo &cfg) {
  if (!cfg.esValida()) return;
  estadoActual = cfg.estado;
  modoAuto = cfg.modoAuto;
  tiempoRojoMs = cfg.tiempoRojoMs;
  tiempoAmarilloMs = cfg.tiempoAmarilloMs;
  tiempoVerdeMs = cfg.tiempoVerdeMs;
  ultimoCambioEstadoMs = 0;
}

void SemaforoLogica::exportarConfiguracion(ConfigSemaforo &cfg) const {
  cfg.estado = estadoActual;
  cfg.modoAuto = modoAuto;
  cfg.tiempoRojoMs = tiempoRojoMs;
  cfg.tiempoAmarilloMs = tiempoAmarilloMs;
  cfg.tiempoVerdeMs = tiempoVerdeMs;
}
