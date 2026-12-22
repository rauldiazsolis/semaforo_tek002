#pragma once

class IHardwareWifi {
public:
  virtual ~IHardwareWifi() = default;

  virtual void iniciarSTA(const char *ssid, const char *password) = 0;
  virtual bool estaConectadoSTA() = 0;
  virtual void iniciarAP(const char *ssidAP) = 0;
  virtual void detenerAP() = 0;
  virtual unsigned long tiempoActualMs() = 0;
};

