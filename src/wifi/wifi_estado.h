#pragma once

#include <cstdint>

enum class EstadoWifi : uint8_t {
  INACTIVO = 0,
  CONECTANDO_STA,
  CONECTADO_STA,
  MODO_AP
};

