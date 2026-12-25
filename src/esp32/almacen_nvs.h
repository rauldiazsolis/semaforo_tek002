#pragma once

#include "semaforo/semaforo_config.h"
#include <Preferences.h>

class AlmacenNVS : public IAlmacenConfig {
private:
  const char *namespaceNvs;
  Preferences prefs;

public:
  AlmacenNVS(const char *ns = "semaforo") : namespaceNvs(ns) {}

  bool cargar(ConfigSemaforo &config) override {
    config = ConfigSemaforo();
    if (!prefs.begin(namespaceNvs, true)) return false;

    prefs.getString("ssid", config.ssid, sizeof(config.ssid));
    prefs.getString("pass", config.password, sizeof(config.password));
    prefs.getString("m_host", config.mqttHost, sizeof(config.mqttHost));
    config.mqttPuerto = prefs.getUShort("m_port", config.mqttPuerto);
    prefs.getString("m_user", config.mqttUsuario, sizeof(config.mqttUsuario));
    prefs.getString("m_pass", config.mqttClave, sizeof(config.mqttClave));
    prefs.getString("w_user", config.webUsuario, sizeof(config.webUsuario));
    prefs.getString("w_pass", config.webClave, sizeof(config.webClave));
    config.tiempoRojoMs = prefs.getULong("t_rojo", config.tiempoRojoMs);
    config.tiempoAmarilloMs =
        prefs.getULong("t_amar", config.tiempoAmarilloMs);
    config.tiempoVerdeMs = prefs.getULong("t_verd", config.tiempoVerdeMs);
    config.modoAuto = prefs.getBool("auto", config.modoAuto);

    config.estado = estadoDesdeByte(
        prefs.getUChar("estado", static_cast<uint8_t>(EstadoSemaforo::ROJO)));

    prefs.end();
    return true;
  }

  bool guardar(const ConfigSemaforo &config) override {
    if (!config.esValida()) return false;
    if (!prefs.begin(namespaceNvs, false)) return false;

    prefs.putString("ssid", config.ssid);
    prefs.putString("pass", config.password);
    prefs.putString("m_host", config.mqttHost);
    prefs.putUShort("m_port", config.mqttPuerto);
    prefs.putString("m_user", config.mqttUsuario);
    prefs.putString("m_pass", config.mqttClave);
    prefs.putString("w_user", config.webUsuario);
    prefs.putString("w_pass", config.webClave);
    prefs.putULong("t_rojo", config.tiempoRojoMs);
    prefs.putULong("t_amar", config.tiempoAmarilloMs);
    prefs.putULong("t_verd", config.tiempoVerdeMs);
    prefs.putBool("auto", config.modoAuto);
    prefs.putUChar("estado", static_cast<uint8_t>(config.estado));

    prefs.end();
    return true;
  }
};

