#ifndef HARDWARE_ESP32_H
#define HARDWARE_ESP32_H

#include "hardware_semaforo.h"

class HardwareESP32 : public IHardwareSemaforo {
private:
  int pinRojo;
  int pinAmarillo;
  int pinVerde;
  int pinBoton;

public:
  HardwareESP32(int rojo, int amarillo, int verde, int boton);

  void configurarPines();

  int leerBoton() override;
  unsigned long tiempoActualMs() override;
  void escribirLeds(bool rojo, bool amarillo, bool verde) override;
  void imprimirEstado(const char *nombreEstado) override;
};

#endif

