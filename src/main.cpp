#include "esp32/hardware_esp32.h"
#include "pines.h"
#include "semaforo/semaforo_controlador.h"
#include "semaforo/semaforo_logica.h"
#include <Arduino.h>

HardwareESP32 hardware(PIN_ROJO, PIN_AMARILLO, PIN_VERDE, PIN_BOTON);
SemaforoLogica semaforo;
SemaforoControlador controlador(hardware, semaforo, 50); // 50 ms de debounce

void setup() {
  hardware.configurarPines();
  controlador.iniciar();
}

void loop() { controlador.tick(); }
