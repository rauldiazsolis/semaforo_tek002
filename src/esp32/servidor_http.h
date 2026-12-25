#pragma once

#include "esp32/pagina_web.h"
#include "semaforo/semaforo_canal.h"
#include "semaforo/semaforo_comando.h"
#include "semaforo/semaforo_config.h"
#include "web/web_protocolo.h"
#include "wifi/wifi_gestor.h"
#include <WebServer.h>
#include <WiFi.h>
#include <cstdio>
#include <cstring>

class ServidorHttpESP32 : public ICanalComandos {
private:
  WebServer server;
  WiFiServer sseServer{81};
  WiFiClient sseClient;
  IAlmacenConfig &almacen;
  WifiGestor &wifi;

  EstadoSemaforo estadoActual = EstadoSemaforo::ROJO;
  bool modoAutoActual = false;
  char comandoPendiente[48] = {0};
  bool hayComando = false;
  char webUsuario[33] = {0};
  char webClave[65] = {0};

  bool verificarAuth() {
    if (wifi.obtenerEstado() == EstadoWifi::MODO_AP) return true;
    if (webUsuario[0] == '\0' || webClave[0] == '\0') return true;
    if (server.authenticate(webUsuario, webClave)) return true;
    server.requestAuthentication(BASIC_AUTH, "Semaforo", "No autorizado");
    return false;
  }

  void encolarComando(const char *texto) {
    std::strncpy(comandoPendiente, texto, sizeof(comandoPendiente) - 1);
    comandoPendiente[sizeof(comandoPendiente) - 1] = '\0';
    hayComando = true;
  }

  void manejarGetRaiz() {
    if (!verificarAuth()) return;
    server.send_P(200, "text/html; charset=utf-8", PAGINA_WEB_HTML);
  }

  void manejarNoEncontrado() {
    if (wifi.obtenerEstado() == EstadoWifi::MODO_AP) {
      server.sendHeader("Location", "http://192.168.4.1/", true);
      server.send(302, "text/plain", "");
      return;
    }
    server.send(404, "text/plain", "Not Found");
  }

  void manejarGetEstado() {
    if (!verificarAuth()) return;
    ConfigSemaforo cfg;
    almacen.cargar(cfg);

    char json[200] = {0};
    bool ok = serializarEstadoJson(
        json, sizeof(json), estadoActual, modoAutoActual, cfg.tiempoRojoMs,
        cfg.tiempoAmarilloMs, cfg.tiempoVerdeMs, wifi.obtenerEstado());
    if (!ok) {
      server.send(500, "application/json", "{\"ok\":false}");
      return;
    }
    server.send(200, "application/json", json);
  }

  void manejarPostComando() {
    if (!verificarAuth()) return;
    String cuerpo = server.arg("plain");
    if (cuerpo.length() == 0 && server.hasArg("cmd")) {
      cuerpo = server.arg("cmd");
    }

    ComandoSemaforo cmd = parsearComando(cuerpo.c_str());
    if (cmd.tipo == TipoComando::INVALIDO) {
      server.send(400, "application/json", "{\"ok\":false}");
      return;
    }

    encolarComando(cuerpo.c_str());
    server.send(200, "application/json", "{\"ok\":true}");
  }

  void manejarGetConfig() {
    if (!verificarAuth()) return;
    ConfigSemaforo cfg;
    almacen.cargar(cfg);

    char json[160] = {0};
    if (!serializarConfigJson(json, sizeof(json), cfg)) {
      server.send(500, "application/json", "{\"ok\":false}");
      return;
    }
    server.send(200, "application/json", json);
  }

  void manejarPostConfig() {
    if (!verificarAuth()) return;
    String rojo = server.arg("rojo");
    String amarillo = server.arg("amarillo");
    String verde = server.arg("verde");
    String ssid = server.arg("ssid");
    String pass = server.arg("password");

    ConfigSemaforo cfg;
    almacen.cargar(cfg);

    bool cambioWifi = false;
    bool ok = validarYAplicarConfigWeb(rojo.c_str(), amarillo.c_str(),
                                       verde.c_str(), ssid.c_str(),
                                       pass.c_str(), cfg, cambioWifi);
    if (!ok) {
      server.send(400, "application/json", "{\"ok\":false}");
      return;
    }

    almacen.guardar(cfg);
    char cmdTiempos[48] = {0};
    std::snprintf(cmdTiempos, sizeof(cmdTiempos), "TIEMPOS:%lu,%lu,%lu",
                  cfg.tiempoRojoMs, cfg.tiempoAmarilloMs, cfg.tiempoVerdeMs);
    encolarComando(cmdTiempos);

    server.send(200, "application/json", "{\"ok\":true}");

    if (cambioWifi) {
      wifi.iniciar(cfg.ssid, cfg.password);
    }
  }

  void enviarEventoSse(WiFiClient &cli) {
    ConfigSemaforo cfg;
    almacen.cargar(cfg);

    char json[200] = {0};
    bool ok = serializarEstadoJson(
        json, sizeof(json), estadoActual, modoAutoActual, cfg.tiempoRojoMs,
        cfg.tiempoAmarilloMs, cfg.tiempoVerdeMs, wifi.obtenerEstado());
    if (!ok) return;

    cli.print("data: ");
    cli.print(json);
    cli.print("\n\n");
  }

  void atenderSse() {
    WiFiClient nuevo = sseServer.accept();
    if (!nuevo) return;

    while (nuevo.available()) {
      nuevo.read();
    }

    if (sseClient && sseClient.connected()) {
      sseClient.stop();
    }

    sseClient = nuevo;
    sseClient.print("HTTP/1.1 200 OK\r\n"
                    "Content-Type: text/event-stream\r\n"
                    "Cache-Control: no-cache\r\n"
                    "Connection: keep-alive\r\n"
                    "Access-Control-Allow-Origin: *\r\n\r\n");
    enviarEventoSse(sseClient);
  }

public:
  ServidorHttpESP32(uint16_t puerto, IAlmacenConfig &almacenConfig,
                    WifiGestor &wifiGestor)
      : server(puerto), almacen(almacenConfig), wifi(wifiGestor) {}

  void configurarAuth(const char *usuario, const char *clave) {
    if (usuario == nullptr || clave == nullptr) {
      limpiarAuth();
      return;
    }
    std::strncpy(webUsuario, usuario, sizeof(webUsuario) - 1);
    webUsuario[sizeof(webUsuario) - 1] = '\0';
    std::strncpy(webClave, clave, sizeof(webClave) - 1);
    webClave[sizeof(webClave) - 1] = '\0';
  }

  void limpiarAuth() {
    webUsuario[0] = '\0';
    webClave[0] = '\0';
  }

  void iniciar() {
    server.on("/", HTTP_GET, [this]() { manejarGetRaiz(); });
    server.on("/favicon.ico", HTTP_GET, [this]() { server.send(204); });
    server.on("/api/estado", HTTP_GET, [this]() { manejarGetEstado(); });
    server.on("/api/comando", HTTP_POST, [this]() { manejarPostComando(); });
    server.on("/api/config", HTTP_GET, [this]() { manejarGetConfig(); });
    server.on("/api/config", HTTP_POST, [this]() { manejarPostConfig(); });
    server.onNotFound([this]() { manejarNoEncontrado(); });
    server.begin();
    sseServer.begin();
  }

  void tick() {
    server.handleClient();
    atenderSse();
  }

  bool leerComando(char *buffer, std::size_t maxLen) override {
    if (!hayComando || buffer == nullptr || maxLen == 0) return false;
    std::strncpy(buffer, comandoPendiente, maxLen - 1);
    buffer[maxLen - 1] = '\0';
    hayComando = false;
    return true;
  }

  void notificarEstado(EstadoSemaforo estado, bool modoAuto) override {
    estadoActual = estado;
    modoAutoActual = modoAuto;
    if (sseClient && sseClient.connected()) {
      enviarEventoSse(sseClient);
    }
  }
};

