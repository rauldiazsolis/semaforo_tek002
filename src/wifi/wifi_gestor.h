#pragma once

#include "wifi_estado.h"
#include "wifi_hardware.h"
#include <cstring>

class WifiGestor {
private:
  IHardwareWifi &hw;
  EstadoWifi estadoActual;
  unsigned long timeoutStaMs;
  unsigned long reintentoStaMs;
  unsigned long inicioMarcaMs;
  bool esperandoReintento;
  const char *nombreAP;
  char ssidSta[33];
  char passwordSta[65];

  void iniciarIntentoSTA() {
    esperandoReintento = false;
    hw.iniciarSTA(ssidSta, passwordSta);
    inicioMarcaMs = hw.tiempoActualMs();
    estadoActual = EstadoWifi::CONECTANDO_STA;
  }

public:
  WifiGestor(IHardwareWifi &hardware, unsigned long timeoutConexionMs = 10000,
             const char *ssidApPorDefecto = "Semaforo-Setup",
             unsigned long intervaloReintentoMs = 15000)
      : hw(hardware), estadoActual(EstadoWifi::INACTIVO),
        timeoutStaMs(timeoutConexionMs), reintentoStaMs(intervaloReintentoMs),
        inicioMarcaMs(0), esperandoReintento(false), nombreAP(ssidApPorDefecto),
        ssidSta{0}, passwordSta{0} {}

  void iniciar(const char *ssid, const char *password) {
    esperandoReintento = false;
    if (ssid == nullptr || ssid[0] == '\0') {
      ssidSta[0] = '\0';
      passwordSta[0] = '\0';
      estadoActual = EstadoWifi::INACTIVO;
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

  void forzarModoAP() {
    esperandoReintento = false;
    hw.iniciarAP(nombreAP);
    estadoActual = EstadoWifi::MODO_AP;
  }

  void alternarModoAP() {
    if (estadoActual != EstadoWifi::MODO_AP) {
      forzarModoAP();
      return;
    }

    hw.detenerAP();
    esperandoReintento = false;
    if (ssidSta[0] != '\0') {
      iniciarIntentoSTA();
      return;
    }
    estadoActual = EstadoWifi::INACTIVO;
  }

  // Avanza la máquina de estados WiFi sin bloquear.
  // Devuelve true si hubo una transición de EstadoWifi.
  bool tick() {
    EstadoWifi estadoAnterior = estadoActual;
    unsigned long ahoraMs = hw.tiempoActualMs();

    switch (estadoActual) {
    case EstadoWifi::CONECTANDO_STA:
      if (hw.estaConectadoSTA()) {
        estadoActual = EstadoWifi::CONECTADO_STA;
        break;
      }
      if ((ahoraMs - inicioMarcaMs) >= timeoutStaMs) {
        estadoActual = EstadoWifi::INACTIVO;
        esperandoReintento = true;
        inicioMarcaMs = ahoraMs;
      }
      break;

    case EstadoWifi::CONECTADO_STA:
      if (!hw.estaConectadoSTA()) {
        iniciarIntentoSTA();
      }
      break;

    case EstadoWifi::INACTIVO:
      if (esperandoReintento && (ahoraMs - inicioMarcaMs) >= reintentoStaMs) {
        iniciarIntentoSTA();
      }
      break;

    case EstadoWifi::MODO_AP:
      break;
    }

    return estadoActual != estadoAnterior;
  }

  EstadoWifi obtenerEstado() const { return estadoActual; }
};
