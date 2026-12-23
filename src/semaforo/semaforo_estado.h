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

inline EstadoSemaforo estadoDesdeByte(uint8_t valor) {
  switch (valor) {
  case 0:
    return EstadoSemaforo::ROJO;
  case 1:
    return EstadoSemaforo::AMARILLO;
  case 2:
    return EstadoSemaforo::VERDE;
  default:
    return EstadoSemaforo::ROJO;
  }
}

