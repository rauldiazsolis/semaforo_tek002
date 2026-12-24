#pragma once

#include <cstdint>

// Contrato de abstracción de hardware (HAL) para el semáforo.
// Permite intercambiar el ESP32 real por un mock en tests sin tocar la lógica.
class IHardwareSemaforo {
public:
  virtual ~IHardwareSemaforo() = default;

  virtual int leerBoton() = 0;
  virtual unsigned long tiempoActualMs() = 0;
  virtual void escribirLeds(bool rojo, bool amarillo, bool verde) = 0;
  virtual void configurarBrillo(uint8_t porcentaje) { (void)porcentaje; }
  virtual void imprimirEstado(const char *nombreEstado) = 0;
};

