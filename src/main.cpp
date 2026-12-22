#include "esp32/hardware_esp32.h"
#include "esp32/sistema_red_esp32.h"
#include "pines.h"
#include "semaforo/semaforo_controlador.h"
#include "semaforo/semaforo_logica.h"
#include <Arduino.h>

HardwareESP32 hardware(PIN_ROJO, PIN_AMARILLO, PIN_VERDE, PIN_BOTON);
SistemaRedESP32 red("Semaforo-TEK002", "Semaforo-Setup");
SemaforoLogica semaforo;
SemaforoControlador controlador(hardware, semaforo, 25, &red.canal(),
                                &red.almacen());

void setup() {
  hardware.configurarPines();
  red.iniciar(controlador);
}

void loop() {
  controlador.tick();
  red.tick(controlador.consumirLongClick());
}
