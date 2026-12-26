#pragma once

#include "wifi/wifi_hardware.h"
#include <Arduino.h>
#include <WiFi.h>

class HardwareWifiESP32 : public IHardwareWifi {
public:
  void iniciarSTA(const char *ssid, const char *password) override {
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.setAutoReconnect(false);
#if defined(CONFIG_IDF_TARGET_ESP32C3)
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
#endif
    WiFi.disconnect(false);
    WiFi.begin(ssid, password);
  }

  bool estaConectadoSTA() override { return WiFi.status() == WL_CONNECTED; }

  void iniciarAP(const char *ssidAP) override {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(ssidAP);
  }

  void detenerAP() override {
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
  }

  unsigned long tiempoActualMs() override { return millis(); }
};

