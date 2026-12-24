#include "semaforo_comando.h"
#include <cctype>
#include <cstdlib>
#include <cstring>

namespace {

bool parsearEnteroPositivo(const char *inicio, const char *fin,
                           unsigned long &salida) {
  size_t len = static_cast<size_t>(fin - inicio);
  char buffer[16];
  if (len == 0 || len >= sizeof(buffer)) return false;

  for (size_t i = 0; i < len; ++i) {
    if (!std::isdigit(static_cast<unsigned char>(inicio[i]))) return false;
  }

  std::memcpy(buffer, inicio, len);
  buffer[len] = '\0';

  unsigned long valor = std::strtoul(buffer, nullptr, 10);
  if (valor == 0) return false;

  salida = valor;
  return true;
}

bool parsearTiempos(const char *arg, ComandoSemaforo &cmd) {
  const char *coma1 = std::strchr(arg, ',');
  if (coma1 == nullptr) return false;

  const char *coma2 = std::strchr(coma1 + 1, ',');
  if (coma2 == nullptr) return false;

  const char *fin = arg + std::strlen(arg);
  unsigned long r = 0, a = 0, v = 0;
  if (!parsearEnteroPositivo(arg, coma1, r)) return false;
  if (!parsearEnteroPositivo(coma1 + 1, coma2, a)) return false;
  if (!parsearEnteroPositivo(coma2 + 1, fin, v)) return false;

  cmd.tipo = TipoComando::CONFIGURAR_TIEMPOS;
  cmd.tiempoRojoMs = r;
  cmd.tiempoAmarilloMs = a;
  cmd.tiempoVerdeMs = v;
  return true;
}

bool parsearBrillo(const char *arg, ComandoSemaforo &cmd) {
  size_t len = std::strlen(arg);
  if (len == 0 || len > 3) return false;

  for (size_t i = 0; i < len; ++i) {
    if (!std::isdigit(static_cast<unsigned char>(arg[i]))) return false;
  }

  unsigned long valor = std::strtoul(arg, nullptr, 10);
  if (valor > 100) return false;

  cmd.tipo = TipoComando::CONFIGURAR_BRILLO;
  cmd.brilloPct = static_cast<uint8_t>(valor);
  return true;
}

} // namespace

ComandoSemaforo parsearComando(const char *texto) {
  ComandoSemaforo cmd;
  if (texto == nullptr) return cmd;

  if (std::strcmp(texto, "NEXT") == 0) {
    cmd.tipo = TipoComando::SIGUIENTE;
    return cmd;
  }

  if (std::strcmp(texto, "HELP") == 0 || std::strcmp(texto, "?") == 0) {
    cmd.tipo = TipoComando::AYUDA;
    return cmd;
  }

  if (std::strcmp(texto, "SET:ROJO") == 0) {
    cmd.tipo = TipoComando::FIJAR_ESTADO;
    cmd.estado = EstadoSemaforo::ROJO;
    return cmd;
  }

  if (std::strcmp(texto, "SET:AMARILLO") == 0) {
    cmd.tipo = TipoComando::FIJAR_ESTADO;
    cmd.estado = EstadoSemaforo::AMARILLO;
    return cmd;
  }

  if (std::strcmp(texto, "SET:VERDE") == 0) {
    cmd.tipo = TipoComando::FIJAR_ESTADO;
    cmd.estado = EstadoSemaforo::VERDE;
    return cmd;
  }

  if (std::strcmp(texto, "SET:NOCTURNO") == 0) {
    cmd.tipo = TipoComando::FIJAR_ESTADO;
    cmd.estado = EstadoSemaforo::NOCTURNO;
    return cmd;
  }

  if (std::strcmp(texto, "AUTO:1") == 0) {
    cmd.tipo = TipoComando::MODO_AUTO;
    cmd.modoAuto = true;
    return cmd;
  }

  if (std::strcmp(texto, "AUTO:0") == 0) {
    cmd.tipo = TipoComando::MODO_AUTO;
    cmd.modoAuto = false;
    return cmd;
  }

  if (std::strncmp(texto, "TIEMPOS:", 8) == 0) {
    parsearTiempos(texto + 8, cmd);
    return cmd;
  }

  if (std::strncmp(texto, "BRILLO:", 7) == 0) {
    parsearBrillo(texto + 7, cmd);
    return cmd;
  }

  return cmd;
}
