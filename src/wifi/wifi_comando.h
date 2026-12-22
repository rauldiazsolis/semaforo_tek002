#pragma once

#include <cstddef>
#include <cstring>

// Parsea un comando estricto con formato "WIFI:<ssid>,<password>".
// Devuelve true si el formato y las longitudes son válidos.
inline bool parsearComandoWifi(const char *texto, char *ssidOut,
                               std::size_t maxSsid, char *passOut,
                               std::size_t maxPass) {
  if (texto == nullptr || ssidOut == nullptr || passOut == nullptr) {
    return false;
  }
  if (maxSsid == 0 || maxPass == 0) return false;
  if (std::strncmp(texto, "WIFI:", 5) != 0) return false;

  const char *inicio = texto + 5;
  const char *coma = std::strchr(inicio, ',');
  if (coma == nullptr) return false;

  std::size_t ssidLen = static_cast<std::size_t>(coma - inicio);
  if (ssidLen == 0 || ssidLen >= maxSsid) return false;

  const char *passInicio = coma + 1;
  std::size_t passLen = std::strlen(passInicio);
  if (passLen >= maxPass) return false;

  std::memcpy(ssidOut, inicio, ssidLen);
  ssidOut[ssidLen] = '\0';

  std::memcpy(passOut, passInicio, passLen);
  passOut[passLen] = '\0';
  return true;
}

