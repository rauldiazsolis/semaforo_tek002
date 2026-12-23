#pragma once

#include "semaforo_estado.h"

// Comandos estrictos soportados (case-sensitive):
// - "NEXT"                    : avanza al siguiente estado
// - "SET:ROJO"                : fija el estado en ROJO
// - "SET:AMARILLO"            : fija el estado en AMARILLO
// - "SET:VERDE"               : fija el estado en VERDE
// - "AUTO:1"                  : activa el modo automático
// - "AUTO:0"                  : desactiva el modo automático
// - "TIEMPOS:<r>,<a>,<v>"     : configura duraciones en ms (enteros > 0)

enum class TipoComando {
  INVALIDO = 0,
  SIGUIENTE,
  FIJAR_ESTADO,
  MODO_AUTO,
  CONFIGURAR_TIEMPOS
};

struct ComandoSemaforo {
  TipoComando tipo = TipoComando::INVALIDO;
  EstadoSemaforo estado = EstadoSemaforo::ROJO;
  bool modoAuto = false;
  unsigned long tiempoRojoMs = 0;
  unsigned long tiempoAmarilloMs = 0;
  unsigned long tiempoVerdeMs = 0;
};

ComandoSemaforo parsearComando(const char *texto);
