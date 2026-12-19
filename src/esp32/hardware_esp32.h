#pragma once

#include "semaforo/semaforo_hardware.h"
#include <Arduino.h>

class HardwareESP32 : public IHardwareSemaforo {
  int pinRojo, pinAmarillo, pinVerde, pinBoton;

public:
  HardwareESP32(int rojo, int amarillo, int verde, int boton)
      : pinRojo(rojo), pinAmarillo(amarillo), pinVerde(verde), pinBoton(boton) {}

  void configurarPines() {
    Serial.begin(115200);
    pinMode(pinRojo, OUTPUT);
    pinMode(pinAmarillo, OUTPUT);
    pinMode(pinVerde, OUTPUT);
    pinMode(pinBoton, INPUT_PULLUP);
  }

  int leerBoton() override { return digitalRead(pinBoton); }
  unsigned long tiempoActualMs() override { return millis(); }

  void escribirLeds(bool rojo, bool amarillo, bool verde) override {
    digitalWrite(pinRojo, rojo ? HIGH : LOW);
    digitalWrite(pinAmarillo, amarillo ? HIGH : LOW);
    digitalWrite(pinVerde, verde ? HIGH : LOW);
  }

  void imprimirEstado(const char *nombreEstado) override {
    Serial.print("Estado actual: ");
    Serial.println(nombreEstado);
  }
};

