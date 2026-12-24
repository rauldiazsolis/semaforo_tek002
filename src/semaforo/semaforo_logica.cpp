#include "semaforo_logica.h"

SemaforoLogica::SemaforoLogica()
    : estadoActual(EstadoSemaforo::ROJO), modoAuto(false),
      destelloEncendido(true), brilloPct(100), tiempoRojoMs(1500),
      tiempoAmarilloMs(1000), tiempoVerdeMs(1500), ultimoCambioEstadoMs(0) {}

void SemaforoLogica::avanzarEstado(unsigned long tiempoActualMs) {
  estadoActual = siguienteEstado(estadoActual);
  ultimoCambioEstadoMs = tiempoActualMs;
}

bool SemaforoLogica::actualizar(unsigned long tiempoActualMs) {
  if (!modoAuto || estadoActual == EstadoSemaforo::NOCTURNO) return false;

  unsigned long duracionMs = obtenerTiempoEstadoMs(estadoActual);
  if ((tiempoActualMs - ultimoCambioEstadoMs) < duracionMs) return false;

  avanzarEstado(tiempoActualMs);
  return true;
}

bool SemaforoLogica::actualizarDestello(unsigned long tiempoActualMs) {
  if (estadoActual != EstadoSemaforo::NOCTURNO) return false;
  if ((tiempoActualMs - ultimoCambioEstadoMs) < PERIODO_NOCTURNO_MS) {
    return false;
  }
  destelloEncendido = !destelloEncendido;
  ultimoCambioEstadoMs = tiempoActualMs;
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
    if (estadoActual == EstadoSemaforo::NOCTURNO) {
      destelloEncendido = true;
    }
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

  case TipoComando::CONFIGURAR_BRILLO:
    brilloPct = cmd.brilloPct;
    return false;

  case TipoComando::AYUDA:
  case TipoComando::INVALIDO:
  default:
    return false;
  }
}

EstadoSemaforo SemaforoLogica::obtenerEstado() const { return estadoActual; }

const char *SemaforoLogica::obtenerNombreEstado() const {
  switch (estadoActual) {
  case EstadoSemaforo::ROJO:
    return "ROJO";
  case EstadoSemaforo::AMARILLO:
    return "AMARILLO";
  case EstadoSemaforo::VERDE:
    return "VERDE";
  case EstadoSemaforo::NOCTURNO:
    return "NOCTURNO";
  default:
    return "DESCONOCIDO";
  }
}

bool SemaforoLogica::esModoAuto() const { return modoAuto; }

bool SemaforoLogica::amarilloEncendido() const {
  if (estadoActual == EstadoSemaforo::AMARILLO) return true;
  if (estadoActual == EstadoSemaforo::NOCTURNO) return destelloEncendido;
  return false;
}

uint8_t SemaforoLogica::obtenerBrilloPct() const { return brilloPct; }

unsigned long
SemaforoLogica::obtenerTiempoEstadoMs(EstadoSemaforo estado) const {
  switch (estado) {
  case EstadoSemaforo::ROJO:
    return tiempoRojoMs;
  case EstadoSemaforo::AMARILLO:
    return tiempoAmarilloMs;
  case EstadoSemaforo::VERDE:
    return tiempoVerdeMs;
  default:
    return tiempoRojoMs;
  }
}

void SemaforoLogica::aplicarConfiguracion(const ConfigSemaforo &cfg) {
  if (!cfg.esValida()) return;
  estadoActual = cfg.estado;
  modoAuto = (cfg.estado == EstadoSemaforo::NOCTURNO) ? false : cfg.modoAuto;
  destelloEncendido = true;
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
