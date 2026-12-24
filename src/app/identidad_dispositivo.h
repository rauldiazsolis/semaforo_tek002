#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>

inline bool formatearDeviceId(const uint8_t mac[6], char *out,
                              std::size_t maxLen) {
  if (mac == nullptr || out == nullptr || maxLen == 0) return false;
  int escritos =
      std::snprintf(out, maxLen, "semaforo-%02x%02x", mac[4], mac[5]);
  return escritos > 0 && static_cast<std::size_t>(escritos) < maxLen;
}

inline bool formatearNombreAp(const uint8_t mac[6], char *out,
                              std::size_t maxLen) {
  if (mac == nullptr || out == nullptr || maxLen == 0) return false;
  int escritos =
      std::snprintf(out, maxLen, "Semaforo-%02X%02X", mac[4], mac[5]);
  return escritos > 0 && static_cast<std::size_t>(escritos) < maxLen;
}

inline bool formatearTopicoMqtt(const char *usuario, const char *deviceId,
                                const char *subtopico, char *out,
                                std::size_t maxLen) {
  if (usuario == nullptr || deviceId == nullptr || subtopico == nullptr ||
      out == nullptr || maxLen == 0) {
    return false;
  }
  if (usuario[0] == '\0' || deviceId[0] == '\0' || subtopico[0] == '\0') {
    return false;
  }
  int escritos = std::snprintf(out, maxLen, "dispositivos/%s/%s/semaforo/%s",
                               usuario, deviceId, subtopico);
  return escritos > 0 && static_cast<std::size_t>(escritos) < maxLen;
}

