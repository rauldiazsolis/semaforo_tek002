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
    config.tiempoRojoMs = prefs.getULong("t_rojo", config.tiempoRojoMs);
    config.tiempoAmarilloMs =
        prefs.getULong("t_amar", config.tiempoAmarilloMs);
    config.tiempoVerdeMs = prefs.getULong("t_verd", config.tiempoVerdeMs);
    config.modoAuto = prefs.getBool("auto", config.modoAuto);

    uint8_t estadoRaw =
        prefs.getUChar("estado", static_cast<uint8_t>(EstadoSemaforo::ROJO));
    config.estado = (estadoRaw <= static_cast<uint8_t>(EstadoSemaforo::VERDE))
                        ? static_cast<EstadoSemaforo>(estadoRaw)
                        : EstadoSemaforo::ROJO;

    prefs.end();
    return true;
  }

  bool guardar(const ConfigSemaforo &config) override {
    if (!config.esValida()) return false;
    if (!prefs.begin(namespaceNvs, false)) return false;

    prefs.putString("ssid", config.ssid);
    prefs.putString("pass", config.password);
    prefs.putULong("t_rojo", config.tiempoRojoMs);
    prefs.putULong("t_amar", config.tiempoAmarilloMs);
    prefs.putULong("t_verd", config.tiempoVerdeMs);
    prefs.putBool("auto", config.modoAuto);
    prefs.putUChar("estado", static_cast<uint8_t>(config.estado));

    prefs.end();
    return true;
  }
};

