#pragma once

#include "semaforo/semaforo_hardware.h"

// Mock en memoria de IHardwareSemaforo para probar SemaforoControlador en PC.
class HardwareMock : public IHardwareSemaforo {
public:
  // Entradas simuladas que configura el test
  int lecturaBoton = 1; // HIGH en reposo
  unsigned long tiempoMs = 0;

  // Salidas observadas por el test
  bool ledRojo = false;
  bool ledAmarillo = false;
  bool ledVerde = false;
  const char *ultimoEstado = "";
  int vecesLedsActualizados = 0;
  int vecesImpreso = 0;

  int leerBoton() override { return lecturaBoton; }
  unsigned long tiempoActualMs() override { return tiempoMs; }

  void escribirLeds(bool rojo, bool amarillo, bool verde) override {
    ledRojo = rojo;
    ledAmarillo = amarillo;
    ledVerde = verde;
    vecesLedsActualizados++;
  }

  void imprimirEstado(const char *nombreEstado) override {
    ultimoEstado = nombreEstado;
    vecesImpreso++;
  }
};
