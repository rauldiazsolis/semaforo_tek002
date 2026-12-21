#include "semaforo_logica.h"

SemaforoLogica::SemaforoLogica(unsigned long debounceMs)
    : estadoActual(ROJO), estadoBotonEstable(1), // HIGH en reposo
      ultimaLectura(1), ultimoTiempoCambio(0), tiempoDebounce(debounceMs),
      modoAuto(false), tiempoRojoMs(3000), tiempoAmarilloMs(1000),
      tiempoVerdeMs(3000), ultimoCambioEstadoMs(0) {}

void SemaforoLogica::avanzarEstado(unsigned long tiempoActualMs) {
  estadoActual = static_cast<EstadoSemaforo>((estadoActual + 1) % 3);
  ultimoCambioEstadoMs = tiempoActualMs;
}

bool SemaforoLogica::actualizar(int lecturaBoton,
                                unsigned long tiempoActualMs) {
  bool huboCambio = false;

  if (lecturaBoton != ultimaLectura) {
    ultimoTiempoCambio = tiempoActualMs;
  }

  if ((tiempoActualMs - ultimoTiempoCambio) > tiempoDebounce &&
      lecturaBoton != estadoBotonEstable) {
    estadoBotonEstable = lecturaBoton;

    // Flanco descendente válido (presionado = 0 / LOW)
    if (estadoBotonEstable == 0) {
      modoAuto = false;
      avanzarEstado(tiempoActualMs);
      huboCambio = true;
    }
  }

  ultimaLectura = lecturaBoton;

  if (huboCambio || !modoAuto) return huboCambio;

  unsigned long duracionMs = obtenerTiempoEstadoMs(estadoActual);
  if ((tiempoActualMs - ultimoCambioEstadoMs) >= duracionMs) {
    avanzarEstado(tiempoActualMs);
    return true;
  }

  return false;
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
