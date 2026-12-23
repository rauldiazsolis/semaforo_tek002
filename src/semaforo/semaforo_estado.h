#pragma once
#include <cstdint>

enum class EstadoSemaforo : uint8_t { ROJO = 0, AMARILLO = 1, VERDE = 2 };

inline EstadoSemaforo siguienteEstado(EstadoSemaforo estado) {
  switch (estado) {
  case EstadoSemaforo::ROJO:
    return EstadoSemaforo::AMARILLO;
  case EstadoSemaforo::AMARILLO:
    return EstadoSemaforo::VERDE;
  case EstadoSemaforo::VERDE:
    return EstadoSemaforo::ROJO;
  }
  return EstadoSemaforo::ROJO;
}

