#include "esp32/almacen_nvs.h"
#include "esp32/canal_ble.h"
#include "esp32/hardware_esp32.h"
#include "pines.h"
#include "semaforo/semaforo_controlador.h"
#include "semaforo/semaforo_logica.h"
#include <Arduino.h>

HardwareESP32 hardware(PIN_ROJO, PIN_AMARILLO, PIN_VERDE, PIN_BOTON);
CanalBLE canalBle("Semaforo-TEK002");
AlmacenNVS almacen;
SemaforoLogica semaforo;
SemaforoControlador controlador(hardware, semaforo, 25, &canalBle, &almacen);

void setup() {
  hardware.configurarPines();
  canalBle.iniciar();
  controlador.iniciar();
}

void loop() { controlador.tick(); }
