#pragma once

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>

struct ComandoMqttConfig {
  bool valido = false;
  bool limpiar = false;
  char host[65] = {0};
  uint16_t puerto = 8883;
  char usuario[33] = {0};
  char clave[65] = {0};
};

namespace mqtt_detalle {

inline bool copiarSegmento(const char *inicio, const char *fin, char *destino,
                           std::size_t maxLen, bool permitirVacio) {
  std::size_t len = static_cast<std::size_t>(fin - inicio);
  if (len >= maxLen) return false;
  if (!permitirVacio && len == 0) return false;
  if (len > 0) {
    std::memcpy(destino, inicio, len);
  }
  destino[len] = '\0';
  return true;
}

inline bool parsearPuerto(const char *inicio, const char *fin,
                          uint16_t &salida) {
  std::size_t len = static_cast<std::size_t>(fin - inicio);
  if (len == 0 || len > 5) return false;
  char buf[8];
  for (std::size_t i = 0; i < len; ++i) {
    if (!std::isdigit(static_cast<unsigned char>(inicio[i]))) return false;
    buf[i] = inicio[i];
  }
  buf[len] = '\0';
  unsigned long valor = std::strtoul(buf, nullptr, 10);
  if (valor == 0 || valor > 65535) return false;
  salida = static_cast<uint16_t>(valor);
  return true;
}

} // namespace mqtt_detalle

// Formatos soportados:
// - "MQTT:CLEAR"
// - "MQTT:<host>,<puerto>,<usuario>,<clave>"
inline ComandoMqttConfig parsearComandoMqtt(const char *texto) {
  ComandoMqttConfig cmd;
  if (texto == nullptr) return cmd;

  if (std::strcmp(texto, "MQTT:CLEAR") == 0) {
    cmd.valido = true;
    cmd.limpiar = true;
    return cmd;
  }

  if (std::strncmp(texto, "MQTT:", 5) != 0) return cmd;

  const char *arg = texto + 5;
  const char *c1 = std::strchr(arg, ',');
  if (c1 == nullptr) return cmd;
  const char *c2 = std::strchr(c1 + 1, ',');
  if (c2 == nullptr) return cmd;
  const char *c3 = std::strchr(c2 + 1, ',');
  if (c3 == nullptr) return cmd;
  const char *fin = arg + std::strlen(arg);

  if (!mqtt_detalle::copiarSegmento(arg, c1, cmd.host, sizeof(cmd.host), false)) {
    return cmd;
  }
  if (!mqtt_detalle::parsearPuerto(c1 + 1, c2, cmd.puerto)) return cmd;
  if (!mqtt_detalle::copiarSegmento(c2 + 1, c3, cmd.usuario,
                                     sizeof(cmd.usuario), false)) {
    return cmd;
  }
  if (!mqtt_detalle::copiarSegmento(c3 + 1, fin, cmd.clave, sizeof(cmd.clave),
                                     false)) {
    return cmd;
  }

  cmd.valido = true;
  return cmd;
}

