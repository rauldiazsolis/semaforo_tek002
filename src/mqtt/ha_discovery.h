#pragma once

#include <cstddef>
#include <cstdio>

inline bool formatearTopicoDiscoveryHA(const char *componente,
                                       const char *deviceId,
                                       const char *objetoId, char *out,
                                       std::size_t maxLen) {
  if (componente == nullptr || deviceId == nullptr || objetoId == nullptr ||
      out == nullptr || maxLen == 0) {
    return false;
  }
  if (componente[0] == '\0' || deviceId[0] == '\0' || objetoId[0] == '\0') {
    return false;
  }
  int escritos = std::snprintf(out, maxLen, "homeassistant/%s/%s/%s/config",
                               componente, deviceId, objetoId);
  return escritos > 0 && static_cast<std::size_t>(escritos) < maxLen;
}

inline bool construirDiscoveryEstadoJson(const char *usuario,
                                         const char *deviceId, char *out,
                                         std::size_t maxLen) {
  if (usuario == nullptr || deviceId == nullptr || out == nullptr ||
      maxLen == 0) {
    return false;
  }
  if (usuario[0] == '\0' || deviceId[0] == '\0') return false;

  int escritos = std::snprintf(
      out, maxLen,
      "{\"name\":\"Estado\",\"unique_id\":\"%s_estado\","
      "\"state_topic\":\"dispositivos/%s/%s/semaforo/estado\","
      "\"value_template\":\"{{ value_json.estado }}\","
      "\"command_topic\":\"dispositivos/%s/%s/semaforo/comando\","
      "\"command_template\":\"SET:{{ value }}\","
      "\"options\":[\"ROJO\",\"AMARILLO\",\"VERDE\",\"NOCTURNO\"],"
      "\"availability_topic\":\"dispositivos/%s/%s/semaforo/disponibilidad\","
      "\"device\":{\"ids\":[\"%s\"],\"name\":\"%s\",\"mf\":\"TEK-002\","
      "\"mdl\":\"ESP32\"}}",
      deviceId, usuario, deviceId, usuario, deviceId, usuario, deviceId,
      deviceId, deviceId);
  return escritos > 0 && static_cast<std::size_t>(escritos) < maxLen;
}

inline bool construirDiscoveryAutoJson(const char *usuario,
                                       const char *deviceId, char *out,
                                       std::size_t maxLen) {
  if (usuario == nullptr || deviceId == nullptr || out == nullptr ||
      maxLen == 0) {
    return false;
  }
  if (usuario[0] == '\0' || deviceId[0] == '\0') return false;

  int escritos = std::snprintf(
      out, maxLen,
      "{\"name\":\"Modo Auto\",\"unique_id\":\"%s_auto\","
      "\"state_topic\":\"dispositivos/%s/%s/semaforo/estado\","
      "\"value_template\":\"{{ 'ON' if value_json.modoAuto else 'OFF' }}\","
      "\"command_topic\":\"dispositivos/%s/%s/semaforo/comando\","
      "\"payload_on\":\"AUTO:1\",\"payload_off\":\"AUTO:0\","
      "\"availability_topic\":\"dispositivos/%s/%s/semaforo/disponibilidad\","
      "\"device\":{\"ids\":[\"%s\"]}}",
      deviceId, usuario, deviceId, usuario, deviceId, usuario, deviceId,
      deviceId);
  return escritos > 0 && static_cast<std::size_t>(escritos) < maxLen;
}

