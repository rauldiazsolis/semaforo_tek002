#pragma once

#include "semaforo/semaforo_hardware.h"
#include <Arduino.h>

class HardwareESP32 : public IHardwareSemaforo {
  static constexpr uint32_t PWM_FREQ_HZ = 5000;
  static constexpr uint8_t PWM_RES_BITS = 8;

  int pinRojo, pinAmarillo, pinVerde, pinBoton;
  uint8_t brilloDuty = 255;

public:
  HardwareESP32(int rojo, int amarillo, int verde, int boton)
      : pinRojo(rojo), pinAmarillo(amarillo), pinVerde(verde), pinBoton(boton) {}

  void configurarPines() {
    Serial.begin(115200);
    ledcAttach(pinRojo, PWM_FREQ_HZ, PWM_RES_BITS);
    ledcAttach(pinAmarillo, PWM_FREQ_HZ, PWM_RES_BITS);
    ledcAttach(pinVerde, PWM_FREQ_HZ, PWM_RES_BITS);
    pinMode(pinBoton, INPUT_PULLUP);
  }

  int leerBoton() override { return digitalRead(pinBoton); }
  unsigned long tiempoActualMs() override { return millis(); }

  void configurarBrillo(uint8_t porcentaje) override {
    if (porcentaje > 100) porcentaje = 100;
    brilloDuty = static_cast<uint8_t>((porcentaje * 255U) / 100U);
  }

  void escribirLeds(bool rojo, bool amarillo, bool verde) override {
    ledcWrite(pinRojo, rojo ? brilloDuty : 0);
    ledcWrite(pinAmarillo, amarillo ? brilloDuty : 0);
    ledcWrite(pinVerde, verde ? brilloDuty : 0);
  }

  void imprimirEstado(const char *nombreEstado) override {
    Serial.print("Estado actual: ");
    Serial.println(nombreEstado);
  }
};

