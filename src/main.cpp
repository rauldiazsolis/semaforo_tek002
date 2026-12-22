#include "esp32/almacen_nvs.h"
#include "esp32/canal_ble.h"
#include "esp32/hardware_esp32.h"
#include "esp32/servidor_http.h"
#include "esp32/wifi_esp32.h"
#include "pines.h"
#include "semaforo/canal_multiplexor.h"
#include "semaforo/semaforo_controlador.h"
#include "semaforo/semaforo_logica.h"
#include "wifi/wifi_comando.h"
#include "wifi/wifi_gestor.h"
#include <Arduino.h>

HardwareESP32 hardware(PIN_ROJO, PIN_AMARILLO, PIN_VERDE, PIN_BOTON);
CanalBLE canalBle("Semaforo-TEK002");
AlmacenNVS almacen;
HardwareWifiESP32 hardwareWifi;
WifiGestor wifiGestor(hardwareWifi, 10000, "Semaforo-Setup");
ServidorHttpESP32 servidorHttp(80, almacen, wifiGestor);
CanalMultiplexor canalMux;

SemaforoLogica semaforo;
SemaforoControlador controlador(hardware, semaforo, 25, &canalMux, &almacen);

void imprimirEstadoWifi(EstadoWifi estado) {
  switch (estado) {
  case EstadoWifi::CONECTANDO_STA:
    Serial.println("WiFi: conectando en modo STA...");
    break;
  case EstadoWifi::CONECTADO_STA:
    Serial.print("WiFi: conectado (STA) IP: ");
    Serial.println(WiFi.localIP());
    break;
  case EstadoWifi::MODO_AP:
    Serial.print("WiFi: modo AP 'Semaforo-Setup' IP: ");
    Serial.println(WiFi.softAPIP());
    break;
  case EstadoWifi::INACTIVO:
    Serial.println("WiFi: inactivo");
    break;
  }
}

void procesarComandoWifiBle() {
  char buffer[112] = {0};
  bool hayCmd = canalBle.leerComandoWifi(buffer, sizeof(buffer));
  if (!hayCmd) return;

  char ssid[33] = {0};
  char pass[65] = {0};
  if (!parsearComandoWifi(buffer, ssid, sizeof(ssid), pass, sizeof(pass))) {
    Serial.println("WiFi: comando BLE invalido");
    return;
  }

  ConfigSemaforo cfg;
  almacen.cargar(cfg);
  cfg.establecerWifi(ssid, pass);
  almacen.guardar(cfg);

  Serial.print("WiFi: nuevas credenciales guardadas para ");
  Serial.println(cfg.ssid);
  wifiGestor.iniciar(cfg.ssid, cfg.password);
  imprimirEstadoWifi(wifiGestor.obtenerEstado());
}

void setup() {
  hardware.configurarPines();
  canalBle.iniciar();

  canalMux.agregar(&canalBle);
  canalMux.agregar(&servidorHttp);
  controlador.iniciar();

  ConfigSemaforo cfg;
  almacen.cargar(cfg);
  wifiGestor.iniciar(cfg.ssid, cfg.password);
  imprimirEstadoWifi(wifiGestor.obtenerEstado());

  servidorHttp.iniciar();
  Serial.println("HTTP: servidor iniciado en puerto 80");
}

void loop() {
  controlador.tick();
  servidorHttp.tick();
  procesarComandoWifiBle();

  bool hayLongClick = controlador.consumirLongClick();
  if (hayLongClick) {
    wifiGestor.alternarModoAP();
    imprimirEstadoWifi(wifiGestor.obtenerEstado());
  }

  bool cambioWifi = wifiGestor.tick();
  if (cambioWifi) {
    imprimirEstadoWifi(wifiGestor.obtenerEstado());
  }
}
