#pragma once

#include "wifi_estado.h"
#include "wifi_hardware.h"
#include <cstring>

class WifiGestor {
private:
  IHardwareWifi &hw;
  EstadoWifi estadoActual;
  unsigned long timeoutStaMs;
  unsigned long inicioIntentoMs;
  const char *nombreAP;
  char ssidSta[33];
  char passwordSta[65];

  void activarAP() {
    hw.iniciarAP(nombreAP);
    estadoActual = EstadoWifi::MODO_AP;
  }

  void iniciarIntentoSTA() {
    hw.iniciarSTA(ssidSta, passwordSta);
    inicioIntentoMs = hw.tiempoActualMs();
    estadoActual = EstadoWifi::CONECTANDO_STA;
  }

public:
  WifiGestor(IHardwareWifi &hardware, unsigned long timeoutConexionMs = 10000,
             const char *ssidApPorDefecto = "Semaforo-Setup")
      : hw(hardware), estadoActual(EstadoWifi::INACTIVO),
        timeoutStaMs(timeoutConexionMs), inicioIntentoMs(0),
        nombreAP(ssidApPorDefecto), ssidSta{0}, passwordSta{0} {}

  void iniciar(const char *ssid, const char *password) {
    if (ssid == nullptr || ssid[0] == '\0') {
      ssidSta[0] = '\0';
      passwordSta[0] = '\0';
      activarAP();
      return;
    }

    std::strncpy(ssidSta, ssid, sizeof(ssidSta) - 1);
    ssidSta[sizeof(ssidSta) - 1] = '\0';

    if (password == nullptr) {
      passwordSta[0] = '\0';
    } else {
      std::strncpy(passwordSta, password, sizeof(passwordSta) - 1);
      passwordSta[sizeof(passwordSta) - 1] = '\0';
    }

    iniciarIntentoSTA();
  }

  // Avanza la máquina de estados WiFi sin bloquear.
  // Devuelve true si hubo una transición de EstadoWifi.
  bool tick() {
    EstadoWifi estadoAnterior = estadoActual;

    switch (estadoActual) {
    case EstadoWifi::CONECTANDO_STA: {
      if (hw.estaConectadoSTA()) {
        estadoActual = EstadoWifi::CONECTADO_STA;
        break;
      }
      unsigned long transcurrido = hw.tiempoActualMs() - inicioIntentoMs;
      if (transcurrido >= timeoutStaMs) {
        activarAP();
      }
      break;
    }

    case EstadoWifi::CONECTADO_STA:
      if (!hw.estaConectadoSTA()) {
        iniciarIntentoSTA();
      }
      break;

    case EstadoWifi::MODO_AP:
    case EstadoWifi::INACTIVO:
      break;
    }

    return estadoActual != estadoAnterior;
  }

  EstadoWifi obtenerEstado() const { return estadoActual; }
};

