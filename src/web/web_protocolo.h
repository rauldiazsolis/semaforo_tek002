#pragma once

#include "semaforo/semaforo_config.h"
#include "semaforo/semaforo_estado.h"
#include "wifi/wifi_estado.h"
#include <cctype>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace web_detalle {

inline const char *nombreEstadoSemaforo(EstadoSemaforo estado) {
  switch (estado) {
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

inline const char *nombreEstadoWifi(EstadoWifi estado) {
  switch (estado) {
  case EstadoWifi::INACTIVO:
    return "INACTIVO";
  case EstadoWifi::CONECTANDO_STA:
    return "CONECTANDO_STA";
  case EstadoWifi::CONECTADO_STA:
    return "CONECTADO_STA";
  case EstadoWifi::MODO_AP:
    return "MODO_AP";
  default:
    return "DESCONOCIDO";
  }
}

inline bool parsearTiempoPositivo(const char *texto, unsigned long &salida) {
  if (texto == nullptr || texto[0] == '\0') return false;

  for (std::size_t i = 0; texto[i] != '\0'; ++i) {
    if (!std::isdigit(static_cast<unsigned char>(texto[i]))) return false;
  }

  unsigned long valor = std::strtoul(texto, nullptr, 10);
  if (valor == 0) return false;

  salida = valor;
  return true;
}

} // namespace web_detalle

inline bool serializarEstadoJson(char *buffer, std::size_t maxLen,
                                 EstadoSemaforo estado, bool modoAuto,
                                 unsigned long rojoMs, unsigned long amarilloMs,
                                 unsigned long verdeMs, EstadoWifi estadoWifi) {
  if (buffer == nullptr || maxLen == 0) return false;

  int escritos = std::snprintf(
      buffer, maxLen,
      "{\"estado\":\"%s\",\"modoAuto\":%s,\"tiempos\":{\"rojo\":%lu,"
      "\"amarillo\":%lu,\"verde\":%lu},\"wifi\":\"%s\"}",
      web_detalle::nombreEstadoSemaforo(estado), modoAuto ? "true" : "false",
      rojoMs, amarilloMs, verdeMs, web_detalle::nombreEstadoWifi(estadoWifi));

  if (escritos < 0) return false;
  return static_cast<std::size_t>(escritos) < maxLen;
}

inline bool serializarConfigJson(char *buffer, std::size_t maxLen,
                                 const ConfigSemaforo &cfg) {
  if (buffer == nullptr || maxLen == 0) return false;

  // Nunca expone cfg.password por seguridad
  int escritos = std::snprintf(
      buffer, maxLen,
      "{\"rojo\":%lu,\"amarillo\":%lu,\"verde\":%lu,\"ssid\":\"%s\"}",
      cfg.tiempoRojoMs, cfg.tiempoAmarilloMs, cfg.tiempoVerdeMs, cfg.ssid);

  if (escritos < 0) return false;
  return static_cast<std::size_t>(escritos) < maxLen;
}

inline bool validarYAplicarConfigWeb(const char *rojoStr,
                                     const char *amarilloStr,
                                     const char *verdeStr, const char *ssid,
                                     const char *password, ConfigSemaforo &cfg,
                                     bool &cambioWifi) {
  unsigned long r = 0, a = 0, v = 0;
  if (!web_detalle::parsearTiempoPositivo(rojoStr, r)) return false;
  if (!web_detalle::parsearTiempoPositivo(amarilloStr, a)) return false;
  if (!web_detalle::parsearTiempoPositivo(verdeStr, v)) return false;

  bool actualizarWifi = (ssid != nullptr && ssid[0] != '\0');
  if (actualizarWifi) {
    if (std::strlen(ssid) >= sizeof(cfg.ssid)) return false;
    if (password != nullptr && std::strlen(password) >= sizeof(cfg.password)) {
      return false;
    }
  }

  cfg.tiempoRojoMs = r;
  cfg.tiempoAmarilloMs = a;
  cfg.tiempoVerdeMs = v;
  cambioWifi = actualizarWifi;

  if (actualizarWifi) {
    cfg.establecerWifi(ssid, password);
  }

  return true;
}

struct ComandoWebAuth {
  bool valido = false;
  bool limpiar = false;
  char usuario[33] = {0};
  char clave[65] = {0};
};

// Formatos soportados:
// - "WEB:CLEAR"
// - "WEB:<usuario>,<clave>"
inline ComandoWebAuth parsearComandoWebAuth(const char *texto) {
  ComandoWebAuth cmd;
  if (texto == nullptr) return cmd;

  if (std::strcmp(texto, "WEB:CLEAR") == 0) {
    cmd.valido = true;
    cmd.limpiar = true;
    return cmd;
  }

  if (std::strncmp(texto, "WEB:", 4) != 0) return cmd;

  const char *arg = texto + 4;
  const char *coma = std::strchr(arg, ',');
  if (coma == nullptr) return cmd;

  std::size_t lenUser = static_cast<std::size_t>(coma - arg);
  const char *inicioClave = coma + 1;
  std::size_t lenClave = std::strlen(inicioClave);

  if (lenUser == 0 || lenUser >= sizeof(cmd.usuario)) return cmd;
  if (lenClave == 0 || lenClave >= sizeof(cmd.clave)) return cmd;

  std::memcpy(cmd.usuario, arg, lenUser);
  cmd.usuario[lenUser] = '\0';
  std::memcpy(cmd.clave, inicioClave, lenClave);
  cmd.clave[lenClave] = '\0';
  cmd.valido = true;
  return cmd;
}

