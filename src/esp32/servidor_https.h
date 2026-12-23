#pragma once

#include "esp32/cert_https.h"
#include "esp32/pagina_web.h"
#include "semaforo/semaforo_canal.h"
#include "semaforo/semaforo_comando.h"
#include "semaforo/semaforo_config.h"
#include "web/web_protocolo.h"
#include "wifi/wifi_gestor.h"
#include <Arduino.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <esp_https_server.h>

class ServidorHttpsESP32 : public ICanalComandos {
private:
  IAlmacenConfig &almacen;
  WifiGestor &wifi;
  httpd_handle_t server = nullptr;
  portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

  EstadoSemaforo estadoActual = EstadoSemaforo::ROJO;
  bool modoAutoActual = false;
  ConfigSemaforo configSnapshot;

  char comandoPendiente[48] = {0};
  bool hayComando = false;

  ConfigSemaforo configPendiente;
  bool hayConfigPendiente = false;
  bool hayWifiPendiente = false;

  static int hexAInt(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
  }

  static void decodificarUrl(const char *src, std::size_t srcLen, char *dst,
                             std::size_t maxDst) {
    if (maxDst == 0) return;
    std::size_t j = 0;
    for (std::size_t i = 0; i < srcLen && j + 1 < maxDst; ++i) {
      if (src[i] == '+') {
        dst[j++] = ' ';
      } else if (src[i] == '%' && i + 2 < srcLen) {
        int hi = hexAInt(src[i + 1]);
        int lo = hexAInt(src[i + 2]);
        if (hi >= 0 && lo >= 0) {
          dst[j++] = static_cast<char>((hi << 4) | lo);
          i += 2;
        } else {
          dst[j++] = src[i];
        }
      } else {
        dst[j++] = src[i];
      }
    }
    dst[j] = '\0';
  }

  static bool extraerCampoForm(const char *body, const char *clave, char *out,
                               std::size_t maxOut) {
    out[0] = '\0';
    std::size_t claveLen = std::strlen(clave);
    const char *p = body;

    while (p != nullptr && *p != '\0') {
      const char *amp = std::strchr(p, '&');
      std::size_t segLen =
          (amp != nullptr) ? static_cast<std::size_t>(amp - p) : std::strlen(p);

      if (segLen > claveLen && std::strncmp(p, clave, claveLen) == 0 &&
          p[claveLen] == '=') {
        const char *val = p + claveLen + 1;
        std::size_t valLen = segLen - claveLen - 1;
        decodificarUrl(val, valLen, out, maxOut);
        return true;
      }

      p = (amp != nullptr) ? (amp + 1) : nullptr;
    }
    return false;
  }

  static esp_err_t leerCuerpo(httpd_req_t *req, char *buf, std::size_t maxBuf) {
    if (req->content_len <= 0 ||
        static_cast<std::size_t>(req->content_len) >= maxBuf) {
      return ESP_FAIL;
    }
    std::size_t total = 0;
    while (total < req->content_len) {
      int r = httpd_req_recv(req, buf + total, req->content_len - total);
      if (r <= 0) return ESP_FAIL;
      total += static_cast<std::size_t>(r);
    }
    buf[total] = '\0';
    return ESP_OK;
  }

  static esp_err_t enviarJson(httpd_req_t *req, const char *status,
                              const char *json) {
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json, HTTPD_RESP_USE_STRLEN);
  }

  static esp_err_t handlerRaiz(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    return httpd_resp_send(req, PAGINA_WEB_HTML, HTTPD_RESP_USE_STRLEN);
  }

  static esp_err_t handlerFavicon(httpd_req_t *req) {
    httpd_resp_set_status(req, "204 No Content");
    return httpd_resp_send(req, nullptr, 0);
  }

  static esp_err_t handlerGetEstado(httpd_req_t *req) {
    auto *self = static_cast<ServidorHttpsESP32 *>(req->user_ctx);
    EstadoSemaforo est;
    bool autoActivo;
    ConfigSemaforo cfg;

    portENTER_CRITICAL(&self->mux);
    est = self->estadoActual;
    autoActivo = self->modoAutoActual;
    cfg = self->configSnapshot;
    portEXIT_CRITICAL(&self->mux);

    char json[200] = {0};
    bool ok = serializarEstadoJson(
        json, sizeof(json), est, autoActivo, cfg.tiempoRojoMs,
        cfg.tiempoAmarilloMs, cfg.tiempoVerdeMs, self->wifi.obtenerEstado());
    if (!ok) return enviarJson(req, "500 Internal Server Error", "{\"ok\":false}");
    return enviarJson(req, "200 OK", json);
  }

  static esp_err_t handlerPostComando(httpd_req_t *req) {
    auto *self = static_cast<ServidorHttpsESP32 *>(req->user_ctx);
    char cuerpo[48] = {0};
    if (leerCuerpo(req, cuerpo, sizeof(cuerpo)) != ESP_OK) {
      return enviarJson(req, "400 Bad Request", "{\"ok\":false}");
    }

    ComandoSemaforo cmd = parsearComando(cuerpo);
    if (cmd.tipo == TipoComando::INVALIDO) {
      return enviarJson(req, "400 Bad Request", "{\"ok\":false}");
    }

    portENTER_CRITICAL(&self->mux);
    std::strncpy(self->comandoPendiente, cuerpo,
                 sizeof(self->comandoPendiente) - 1);
    self->comandoPendiente[sizeof(self->comandoPendiente) - 1] = '\0';
    self->hayComando = true;
    portEXIT_CRITICAL(&self->mux);

    return enviarJson(req, "200 OK", "{\"ok\":true}");
  }

  static esp_err_t handlerGetConfig(httpd_req_t *req) {
    auto *self = static_cast<ServidorHttpsESP32 *>(req->user_ctx);
    ConfigSemaforo cfg;

    portENTER_CRITICAL(&self->mux);
    cfg = self->configSnapshot;
    portEXIT_CRITICAL(&self->mux);

    char json[160] = {0};
    if (!serializarConfigJson(json, sizeof(json), cfg)) {
      return enviarJson(req, "500 Internal Server Error", "{\"ok\":false}");
    }
    return enviarJson(req, "200 OK", json);
  }

  static esp_err_t handlerPostConfig(httpd_req_t *req) {
    auto *self = static_cast<ServidorHttpsESP32 *>(req->user_ctx);
    char cuerpo[220] = {0};
    if (leerCuerpo(req, cuerpo, sizeof(cuerpo)) != ESP_OK) {
      return enviarJson(req, "400 Bad Request", "{\"ok\":false}");
    }

    char rojo[16] = {0};
    char amarillo[16] = {0};
    char verde[16] = {0};
    char ssid[34] = {0};
    char pass[66] = {0};

    extraerCampoForm(cuerpo, "rojo", rojo, sizeof(rojo));
    extraerCampoForm(cuerpo, "amarillo", amarillo, sizeof(amarillo));
    extraerCampoForm(cuerpo, "verde", verde, sizeof(verde));
    extraerCampoForm(cuerpo, "ssid", ssid, sizeof(ssid));
    extraerCampoForm(cuerpo, "password", pass, sizeof(pass));

    ConfigSemaforo cfg;
    portENTER_CRITICAL(&self->mux);
    cfg = self->configSnapshot;
    portEXIT_CRITICAL(&self->mux);

    bool cambioWifi = false;
    if (!validarYAplicarConfigWeb(rojo, amarillo, verde, ssid, pass, cfg,
                                  cambioWifi)) {
      return enviarJson(req, "400 Bad Request", "{\"ok\":false}");
    }

    portENTER_CRITICAL(&self->mux);
    self->configSnapshot = cfg;
    self->configPendiente = cfg;
    self->hayConfigPendiente = true;
    if (cambioWifi) self->hayWifiPendiente = true;
    std::snprintf(self->comandoPendiente, sizeof(self->comandoPendiente),
                  "TIEMPOS:%lu,%lu,%lu", cfg.tiempoRojoMs, cfg.tiempoAmarilloMs,
                  cfg.tiempoVerdeMs);
    self->hayComando = true;
    portEXIT_CRITICAL(&self->mux);

    return enviarJson(req, "200 OK", "{\"ok\":true}");
  }

  void registrarRuta(const char *uri, httpd_method_t method,
                     esp_err_t (*handler)(httpd_req_t *)) {
    httpd_uri_t ruta = {};
    ruta.uri = uri;
    ruta.method = method;
    ruta.handler = handler;
    ruta.user_ctx = this;
    httpd_register_uri_handler(server, &ruta);
  }

public:
  ServidorHttpsESP32(IAlmacenConfig &almacenConfig, WifiGestor &wifiGestor)
      : almacen(almacenConfig), wifi(wifiGestor) {}

  void iniciar() {
    almacen.cargar(configSnapshot);

    httpd_ssl_config_t conf = HTTPD_SSL_CONFIG_DEFAULT();
    conf.servercert = reinterpret_cast<const uint8_t *>(CERT_HTTPS_PEM);
    conf.servercert_len = sizeof(CERT_HTTPS_PEM);
    conf.prvtkey_pem = reinterpret_cast<const uint8_t *>(KEY_HTTPS_PEM);
    conf.prvtkey_len = sizeof(KEY_HTTPS_PEM);
    conf.httpd.max_open_sockets = 1;
    conf.httpd.stack_size = 8192;
    conf.httpd.lru_purge_enable = true;

    esp_err_t ret = httpd_ssl_start(&server, &conf);
    if (ret != ESP_OK) {
      Serial.print("HTTPS: error al iniciar (");
      Serial.print(static_cast<int>(ret));
      Serial.println(")");
      return;
    }

    registrarRuta("/", HTTP_GET, handlerRaiz);
    registrarRuta("/favicon.ico", HTTP_GET, handlerFavicon);
    registrarRuta("/api/estado", HTTP_GET, handlerGetEstado);
    registrarRuta("/api/comando", HTTP_POST, handlerPostComando);
    registrarRuta("/api/config", HTTP_GET, handlerGetConfig);
    registrarRuta("/api/config", HTTP_POST, handlerPostConfig);
  }

  void tick() {
    ConfigSemaforo cfg;
    bool guardar = false;
    bool reconectar = false;

    portENTER_CRITICAL(&mux);
    if (hayConfigPendiente) {
      cfg = configPendiente;
      guardar = true;
      reconectar = hayWifiPendiente;
      hayConfigPendiente = false;
      hayWifiPendiente = false;
    }
    portEXIT_CRITICAL(&mux);

    if (guardar) {
      almacen.guardar(cfg);
      if (reconectar) wifi.iniciar(cfg.ssid, cfg.password);
    }
  }

  bool leerComando(char *buffer, std::size_t maxLen) override {
    if (buffer == nullptr || maxLen == 0) return false;

    portENTER_CRITICAL(&mux);
    if (!hayComando) {
      portEXIT_CRITICAL(&mux);
      return false;
    }
    std::strncpy(buffer, comandoPendiente, maxLen - 1);
    buffer[maxLen - 1] = '\0';
    hayComando = false;
    portEXIT_CRITICAL(&mux);
    return true;
  }

  void notificarEstado(EstadoSemaforo estado, bool modoAuto) override {
    portENTER_CRITICAL(&mux);
    estadoActual = estado;
    modoAutoActual = modoAuto;
    portEXIT_CRITICAL(&mux);
  }
};

