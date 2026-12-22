#pragma once

#include "semaforo_estado.h"
#include <cstddef>

class ICanalComandos {
public:
  virtual ~ICanalComandos() = default;

  // Si hay un comando pendiente, lo copia en `buffer` (terminado en '\0')
  // y devuelve true. Si no hay comandos pendientes, devuelve false.
  virtual bool leerComando(char *buffer, std::size_t maxLen) = 0;

  // Notifica el estado actual del semáforo y si está en modo automático.
  virtual void notificarEstado(EstadoSemaforo estado, bool modoAuto) = 0;
};

