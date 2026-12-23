#include "app/app_coordinador.h"
#include "esp32/hardware_esp32.h"
#include "esp32/sistema_red_esp32.h"
#include "entrada/canal_boton.h"
#include "pines.h"
#include "semaforo/semaforo_controlador.h"
#include "semaforo/semaforo_logica.h"
#include <Arduino.h>

HardwareESP32 hardware(PIN_ROJO, PIN_AMARILLO, PIN_VERDE, PIN_BOTON);
CanalBoton canalBoton(hardware, 25, 300, 3000);
SistemaRedESP32 red("Semaforo-TEK002", "Semaforo-Setup");
SemaforoLogica semaforo;
SemaforoControlador controlador(hardware, semaforo);
AppCoordinador app(controlador, &red.canal(), &red.almacen());

void setup() {
  hardware.configurarPines();
  red.iniciar(app, &canalBoton);
}

void loop() {
  app.tick();
  red.tick(canalBoton.consumirLongClick());
}
