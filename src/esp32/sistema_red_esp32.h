#pragma once

#include "app/app_coordinador.h"
#include "app/identidad_dispositivo.h"
#include "esp32/almacen_nvs.h"
#ifndef USAR_BLE
#define USAR_BLE 0
#endif

#if USAR_BLE
#include "esp32/canal_ble.h"
#endif
#include "esp32/canal_serial.h"
#include "esp32/cliente_mqtt.h"
#include "esp32/wifi_esp32.h"
#include "mqtt/mqtt_comando.h"
#include "semaforo/canal_multiplexor.h"
#include "wifi/wifi_comando.h"
#include "wifi/wifi_gestor.h"
#include <Arduino.h>
#include <ArduinoOTA.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <cstring>
#include <esp_mac.h>

#ifndef USAR_HTTPS
#define USAR_HTTPS 0
#endif

#if USAR_HTTPS
#include "esp32/servidor_https.h"
#else
#include "esp32/servidor_http.h"
#endif

class SistemaRedESP32 {
private:
#if USAR_BLE
  CanalBLE canalBle;
#endif
  CanalSerial canalSerial;
  AlmacenNVS almacenNvs;
  HardwareWifiESP32 hardwareWifi;
  WifiGestor wifiGestor;
  ClienteMqttESP32 clienteMqtt;

#if USAR_HTTPS
  ServidorHttpsESP32 servidorWeb;
#else
  ServidorHttpESP32 servidorWeb;
#endif

  CanalMultiplexor canalMux;
  DNSServer dnsServer;
  char deviceId[24] = "semaforo";
  char nombreApBuf[24] = "Semaforo-Setup";
  bool mdnsIniciado = false;
  bool dnsIniciado = false;
  bool otaIniciado = false;
  bool webIniciado = false;

  const char *obtenerHostnameMdns() const { return deviceId; }

  void inicializarIdentidad() {
    uint8_t mac[6] = {0};
    if (esp_read_mac(mac, ESP_MAC_WIFI_STA) == ESP_OK) {
      formatearDeviceId(mac, deviceId, sizeof(deviceId));
      formatearNombreAp(mac, nombreApBuf, sizeof(nombreApBuf));
    }
    clienteMqtt.establecerDeviceId(deviceId);
    Serial.print("Dispositivo: ");
    Serial.print(deviceId);
    Serial.print(" | AP: ");
    Serial.print(nombreApBuf);
    Serial.print(" | mDNS: http://");
    Serial.print(deviceId);
    Serial.println(".local/");
  }

  void iniciarMdns() {
    if (mdnsIniciado) return;
    const char *hostname = obtenerHostnameMdns();
    if (!MDNS.begin(hostname)) {
      Serial.println("mDNS: error al iniciar");
      return;
    }
#if USAR_HTTPS
    MDNS.addService("https", "tcp", 443);
#else
    MDNS.addService("http", "tcp", 80);
#endif
    mdnsIniciado = true;
    Serial.print("mDNS: disponible en http");
#if USAR_HTTPS
    Serial.print("s");
#endif
    Serial.print("://");
    Serial.print(hostname);
    Serial.println(".local/");
  }

  void detenerMdns() {
    if (!mdnsIniciado) return;
    MDNS.end();
    mdnsIniciado = false;
  }

  void actualizarMdns(EstadoWifi estado) {
    if (estado == EstadoWifi::CONECTADO_STA) {
      iniciarMdns();
    } else {
      detenerMdns();
    }
  }

  void iniciarDnsCaptive() {
    if (dnsIniciado) return;
    dnsServer.start(53, "*", WiFi.softAPIP());
    dnsIniciado = true;
    Serial.print("DNS: captive portal activo -> ");
    Serial.println(WiFi.softAPIP());
  }

  void detenerDnsCaptive() {
    if (!dnsIniciado) return;
    dnsServer.stop();
    dnsIniciado = false;
  }

  void actualizarDnsCaptive(EstadoWifi estado) {
    if (estado == EstadoWifi::MODO_AP) {
      iniciarDnsCaptive();
    } else {
      detenerDnsCaptive();
    }
  }

  void iniciarOta() {
    if (otaIniciado) return;
    ArduinoOTA.setHostname(deviceId);
    ArduinoOTA.onStart([]() { Serial.println("OTA: iniciando actualizacion..."); });
    ArduinoOTA.onEnd([]() { Serial.println("OTA: completado, reiniciando..."); });
    ArduinoOTA.onError([](ota_error_t error) {
      Serial.print("OTA: error (");
      Serial.print(error);
      Serial.println(")");
    });
    ArduinoOTA.begin();
    otaIniciado = true;
    Serial.print("OTA: listo en ");
    Serial.print(deviceId);
    Serial.println(".local:3232");
  }

  void detenerOta() {
    if (!otaIniciado) return;
    ArduinoOTA.end();
    otaIniciado = false;
  }

  void actualizarOta(EstadoWifi estado) {
    if (estado == EstadoWifi::CONECTADO_STA) {
      iniciarOta();
    } else {
      detenerOta();
    }
  }

  void asegurarServidorWeb(EstadoWifi estado) {
    if (webIniciado || estado == EstadoWifi::INACTIVO) return;
    servidorWeb.iniciar();
    webIniciado = true;
#if USAR_HTTPS
    Serial.println("HTTPS: servidor iniciado en puerto 443");
#else
    Serial.println("HTTP: servidor iniciado en puerto 80");
#endif
  }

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
      Serial.print("WiFi: modo AP '");
      Serial.print(nombreApBuf);
      Serial.print("' IP: ");
      Serial.println(WiFi.softAPIP());
      break;
    case EstadoWifi::INACTIVO:
      Serial.println("WiFi: inactivo");
      break;
    }
  }

  void procesarComandoWifiExterno() {
    char buffer[112] = {0};
    bool hayCmd = false;
#if USAR_BLE
    hayCmd = canalBle.leerComandoWifi(buffer, sizeof(buffer));
#endif
    if (!hayCmd) {
      hayCmd = canalSerial.leerComandoWifi(buffer, sizeof(buffer));
    }
    if (!hayCmd) return;

    char ssid[33] = {0};
    char pass[65] = {0};
    if (!parsearComandoWifi(buffer, ssid, sizeof(ssid), pass, sizeof(pass))) {
      Serial.println("WiFi: comando BLE invalido");
      return;
    }

    ConfigSemaforo cfg;
    almacenNvs.cargar(cfg);
    cfg.establecerWifi(ssid, pass);
    almacenNvs.guardar(cfg);

    Serial.print("WiFi: nuevas credenciales guardadas para ");
    Serial.println(cfg.ssid);
    wifiGestor.iniciar(cfg.ssid, cfg.password);
    EstadoWifi estado = wifiGestor.obtenerEstado();
    imprimirEstadoWifi(estado);
    asegurarServidorWeb(estado);
  }

  void procesarComandoMqttExterno() {
    char buffer[184] = {0};
    bool hayCmd = false;
#if USAR_BLE
    hayCmd = canalBle.leerComandoMqtt(buffer, sizeof(buffer));
#endif
    if (!hayCmd) {
      hayCmd = canalSerial.leerComandoMqtt(buffer, sizeof(buffer));
    }
    if (!hayCmd) return;

    ComandoMqttConfig cmd = parsearComandoMqtt(buffer);
    if (!cmd.valido) {
      Serial.println(
          "MQTT: comando invalido. Use MQTT:<host>,<puerto>,<usuario>,<clave> o MQTT:CLEAR");
      return;
    }

    ConfigSemaforo cfg;
    almacenNvs.cargar(cfg);

    if (cmd.limpiar) {
      cfg.limpiarMqtt();
      almacenNvs.guardar(cfg);
      clienteMqtt.limpiarConfig();
      Serial.println("MQTT: configuracion borrada de NVS");
    } else {
      cfg.establecerMqtt(cmd.host, cmd.puerto, cmd.usuario, cmd.clave);
      almacenNvs.guardar(cfg);
      clienteMqtt.configurar(cfg.mqttHost, cfg.mqttPuerto, cfg.mqttUsuario,
                             cfg.mqttClave);
      Serial.print("MQTT: configuracion guardada para ");
      Serial.print(cfg.mqttUsuario);
      Serial.print("@");
      Serial.print(cfg.mqttHost);
      Serial.print(":");
      Serial.println(cfg.mqttPuerto);
    }

    if (mdnsIniciado) {
      detenerMdns();
      iniciarMdns();
    }
  }

  void procesarComandoWebExterno() {
    char buffer[112] = {0};
    bool hayCmd = false;
#if USAR_BLE
    hayCmd = canalBle.leerComandoWeb(buffer, sizeof(buffer));
#endif
    if (!hayCmd) {
      hayCmd = canalSerial.leerComandoWeb(buffer, sizeof(buffer));
    }
    if (!hayCmd) return;

    ComandoWebAuth cmd = parsearComandoWebAuth(buffer);
    if (!cmd.valido) {
      Serial.println(
          "Web: comando invalido. Use WEB:<usuario>,<clave> o WEB:CLEAR");
      return;
    }

    ConfigSemaforo cfg;
    almacenNvs.cargar(cfg);

    if (cmd.limpiar) {
      cfg.limpiarWebAuth();
      almacenNvs.guardar(cfg);
#if !USAR_HTTPS
      servidorWeb.limpiarAuth();
#endif
      Serial.println("Web: autenticacion desactivada");
    } else {
      cfg.establecerWebAuth(cmd.usuario, cmd.clave);
      almacenNvs.guardar(cfg);
#if !USAR_HTTPS
      servidorWeb.configurarAuth(cfg.webUsuario, cfg.webClave);
#endif
      Serial.print("Web: autenticacion configurada para usuario ");
      Serial.println(cfg.webUsuario);
    }
  }

  void procesarComandoStatusSerial() {
    if (!canalSerial.leerComandoStatus()) return;
    ConfigSemaforo cfg;
    almacenNvs.cargar(cfg);

    Serial.print("Dispositivo: ");
    Serial.print(deviceId);
    Serial.print(" | AP: ");
    Serial.print(nombreApBuf);
    Serial.print(" | mDNS: http://");
    Serial.print(deviceId);
    Serial.println(".local/");

    Serial.print("Semaforo: ");
    switch (cfg.estado) {
    case EstadoSemaforo::ROJO:
      Serial.print("ROJO");
      break;
    case EstadoSemaforo::AMARILLO:
      Serial.print("AMARILLO");
      break;
    case EstadoSemaforo::VERDE:
      Serial.print("VERDE");
      break;
    case EstadoSemaforo::NOCTURNO:
      Serial.print("NOCTURNO");
      break;
    }
    Serial.println(cfg.modoAuto ? " (AUTO)" : " (MANUAL)");

    EstadoWifi estWifi = wifiGestor.obtenerEstado();
    Serial.print("WiFi: ");
    switch (estWifi) {
    case EstadoWifi::CONECTADO_STA:
      Serial.print("CONECTADO_STA ");
      Serial.print(WiFi.localIP());
      break;
    case EstadoWifi::CONECTANDO_STA:
      Serial.print("CONECTANDO_STA");
      break;
    case EstadoWifi::MODO_AP:
      Serial.print("MODO_AP ");
      Serial.print(WiFi.softAPIP());
      break;
    case EstadoWifi::INACTIVO:
      Serial.print("INACTIVO");
      break;
    }
    if (cfg.tieneWifi()) {
      Serial.print(" | SSID: ");
      Serial.print(cfg.ssid);
    }
    Serial.println();

    Serial.print("MQTT: ");
    if (!cfg.tieneMqtt()) {
      Serial.println("sin configurar");
    } else {
      Serial.print(clienteMqtt.estaConectado() ? "conectado (" : "desconectado (");
      Serial.print(cfg.mqttUsuario);
      Serial.print("@");
      Serial.print(cfg.mqttHost);
      Serial.print(":");
      Serial.print(cfg.mqttPuerto);
      Serial.println(")");
    }

    Serial.print("Web: ");
    Serial.print(cfg.tieneWebAuth() ? "auth activa" : "sin auth");
    Serial.print(" | Heap: ");
    Serial.print(ESP.getFreeHeap());
    Serial.print(" B | MaxAlloc: ");
    Serial.print(ESP.getMaxAllocHeap());
    Serial.println(" B");
  }

public:
  SistemaRedESP32(const char *nombreBle = "Semaforo",
                  const char *nombreAp = "Semaforo")
      :
#if USAR_BLE
        canalBle(nombreBle),
#endif
        wifiGestor(hardwareWifi, 10000, nombreApBuf),
#if USAR_HTTPS
        servidorWeb(almacenNvs, wifiGestor)
#else
        servidorWeb(80, almacenNvs, wifiGestor)
#endif
  {
    if (nombreAp != nullptr && nombreAp[0] != '\0') {
      std::strncpy(nombreApBuf, nombreAp, sizeof(nombreApBuf) - 1);
      nombreApBuf[sizeof(nombreApBuf) - 1] = '\0';
    }
#if !USAR_BLE
    (void)nombreBle;
#endif
  }

  ICanalComandos &canal() { return canalMux; }
  IAlmacenConfig &almacen() { return almacenNvs; }

  void iniciar(AppCoordinador &app, ICanalComandos *canalBoton = nullptr) {
    inicializarIdentidad();
#if USAR_BLE
    canalBle.establecerNombre(nombreApBuf);
    canalBle.iniciar();
#endif
    canalSerial.notificarMensaje(TEXTO_BIENVENIDA_CANAL);

    canalMux.agregar(canalBoton);
#if USAR_BLE
    canalMux.agregar(&canalBle);
#endif
    canalMux.agregar(&canalSerial);
    canalMux.agregar(&servidorWeb);
    canalMux.agregar(&clienteMqtt);
    app.iniciar();

    ConfigSemaforo cfg;
    almacenNvs.cargar(cfg);
    if (cfg.tieneMqtt()) {
      clienteMqtt.configurar(cfg.mqttHost, cfg.mqttPuerto, cfg.mqttUsuario,
                             cfg.mqttClave);
    }
#if !USAR_HTTPS
    if (cfg.tieneWebAuth()) {
      servidorWeb.configurarAuth(cfg.webUsuario, cfg.webClave);
      Serial.print("Web: autenticacion activa para usuario ");
      Serial.println(cfg.webUsuario);
    } else {
      Serial.println(
          "Web: sin autenticacion. Envie WEB:<usuario>,<clave> para protegerla");
    }
#endif
    wifiGestor.iniciar(cfg.ssid, cfg.password);
    EstadoWifi estadoInicial = wifiGestor.obtenerEstado();
    imprimirEstadoWifi(estadoInicial);
    asegurarServidorWeb(estadoInicial);
  }

  void tick(bool huboLongClick) {
    if (otaIniciado) {
      ArduinoOTA.handle();
    }
    if (dnsIniciado) {
      dnsServer.processNextRequest();
    }
    if (webIniciado) {
      servidorWeb.tick();
    }
    procesarComandoWifiExterno();
    procesarComandoMqttExterno();
    procesarComandoWebExterno();
    procesarComandoStatusSerial();

    if (huboLongClick || canalSerial.leerComandoAp()) {
      wifiGestor.alternarModoAP();
      EstadoWifi estado = wifiGestor.obtenerEstado();
      imprimirEstadoWifi(estado);
      asegurarServidorWeb(estado);
      actualizarMdns(estado);
      actualizarDnsCaptive(estado);
      actualizarOta(estado);
    }

    bool cambioWifi = wifiGestor.tick();
    if (cambioWifi) {
      EstadoWifi estado = wifiGestor.obtenerEstado();
      imprimirEstadoWifi(estado);
      asegurarServidorWeb(estado);
      actualizarMdns(estado);
      actualizarDnsCaptive(estado);
      actualizarOta(estado);
    }

    clienteMqtt.tick(wifiGestor.obtenerEstado() == EstadoWifi::CONECTADO_STA);
  }
};

