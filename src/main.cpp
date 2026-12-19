#include "semaforo_logica.h"
#include <Arduino.h>

const int PIN_ROJO = 25;
const int PIN_AMARILLO = 26;
const int PIN_VERDE = 27;
const int PIN_BOTON = 14;

SemaforoLogica semaforo(50); // 50 ms de debounce

void aplicarHardware() {
  EstadoSemaforo est = semaforo.obtenerEstado();
  digitalWrite(PIN_ROJO, est == ROJO ? HIGH : LOW);
  digitalWrite(PIN_AMARILLO, est == AMARILLO ? HIGH : LOW);
  digitalWrite(PIN_VERDE, est == VERDE ? HIGH : LOW);

  Serial.print("Estado actual: ");
  Serial.println(semaforo.obtenerNombreEstado());
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_ROJO, OUTPUT);
  pinMode(PIN_AMARILLO, OUTPUT);
  pinMode(PIN_VERDE, OUTPUT);
  pinMode(PIN_BOTON, INPUT_PULLUP);

  aplicarHardware();
}

void loop() {
  int lectura = digitalRead(PIN_BOTON);
  if (semaforo.actualizar(lectura, millis())) {
    aplicarHardware();
  }
}
