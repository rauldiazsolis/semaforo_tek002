#include "esp32/hardware_esp32.h"
#include "semaforo/semaforo_controlador.h"
#include "semaforo/semaforo_logica.h"
#include <Arduino.h>

const int PIN_ROJO = 25;
const int PIN_AMARILLO = 26;
const int PIN_VERDE = 27;
const int PIN_BOTON = 14;

HardwareESP32 hardware(PIN_ROJO, PIN_AMARILLO, PIN_VERDE, PIN_BOTON);
SemaforoLogica semaforo(50); // 50 ms de debounce
SemaforoControlador controlador(hardware, semaforo);

void setup() {
  hardware.configurarPines();
  controlador.iniciar();
}

void loop() { controlador.tick(); }
