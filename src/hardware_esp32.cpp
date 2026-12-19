#include "hardware_esp32.h"
#include <Arduino.h>

HardwareESP32::HardwareESP32(int rojo, int amarillo, int verde, int boton)
    : pinRojo(rojo), pinAmarillo(amarillo), pinVerde(verde), pinBoton(boton) {}

void HardwareESP32::configurarPines() {
  Serial.begin(115200);
  pinMode(pinRojo, OUTPUT);
  pinMode(pinAmarillo, OUTPUT);
  pinMode(pinVerde, OUTPUT);
  pinMode(pinBoton, INPUT_PULLUP);
}

int HardwareESP32::leerBoton() { return digitalRead(pinBoton); }

unsigned long HardwareESP32::tiempoActualMs() { return millis(); }

void HardwareESP32::escribirLeds(bool rojo, bool amarillo, bool verde) {
  digitalWrite(pinRojo, rojo ? HIGH : LOW);
  digitalWrite(pinAmarillo, amarillo ? HIGH : LOW);
  digitalWrite(pinVerde, verde ? HIGH : LOW);
}

void HardwareESP32::imprimirEstado(const char *nombreEstado) {
  Serial.print("Estado actual: ");
  Serial.println(nombreEstado);
}

