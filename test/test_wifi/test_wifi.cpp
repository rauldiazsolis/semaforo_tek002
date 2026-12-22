#include "wifi/wifi_gestor.h"
#ifdef ARDUINO
#include <Arduino.h>
#endif
#include <cstring>
#include <unity.h>

class HardwareWifiMock : public IHardwareWifi {
public:
  bool conectado = false;
  unsigned long tiempoMs = 0;
  int vecesInicioSTA = 0;
  int vecesInicioAP = 0;
  char ultimoSsidSTA[33] = {0};
  char ultimoSsidAP[33] = {0};

  void iniciarSTA(const char *ssid, const char *password) override {
    (void)password;
    vecesInicioSTA++;
    std::strncpy(ultimoSsidSTA, ssid, sizeof(ultimoSsidSTA) - 1);
    ultimoSsidSTA[sizeof(ultimoSsidSTA) - 1] = '\0';
  }

  bool estaConectadoSTA() override { return conectado; }

  void iniciarAP(const char *ssidAP) override {
    vecesInicioAP++;
    std::strncpy(ultimoSsidAP, ssidAP, sizeof(ultimoSsidAP) - 1);
    ultimoSsidAP[sizeof(ultimoSsidAP) - 1] = '\0';
  }

  unsigned long tiempoActualMs() override { return tiempoMs; }
};

void setUp(void) {}
void tearDown(void) {}

void test_wifi_sin_credenciales_arranca_en_modo_ap(void) {
  HardwareWifiMock mock;
  WifiGestor wifi(mock, 10000, "Semaforo-Setup");

  wifi.iniciar("", "");

  TEST_ASSERT_EQUAL(EstadoWifi::MODO_AP, wifi.obtenerEstado());
  TEST_ASSERT_EQUAL(1, mock.vecesInicioAP);
  TEST_ASSERT_EQUAL(0, mock.vecesInicioSTA);
  TEST_ASSERT_EQUAL_STRING("Semaforo-Setup", mock.ultimoSsidAP);
}

void test_wifi_conecta_sta_antes_del_timeout(void) {
  HardwareWifiMock mock;
  WifiGestor wifi(mock, 10000, "Semaforo-Setup");

  mock.tiempoMs = 100;
  wifi.iniciar("MiRed", "Clave123");
  TEST_ASSERT_EQUAL(EstadoWifi::CONECTANDO_STA, wifi.obtenerEstado());
  TEST_ASSERT_EQUAL(1, mock.vecesInicioSTA);

  // En t=5000 aún no conectó -> sigue intentando sin bloquear
  mock.tiempoMs = 5000;
  TEST_ASSERT_FALSE(wifi.tick());
  TEST_ASSERT_EQUAL(EstadoWifi::CONECTANDO_STA, wifi.obtenerEstado());

  // En t=6000 conecta -> pasa a CONECTADO_STA
  mock.tiempoMs = 6000;
  mock.conectado = true;
  TEST_ASSERT_TRUE(wifi.tick());
  TEST_ASSERT_EQUAL(EstadoWifi::CONECTADO_STA, wifi.obtenerEstado());
}

void test_wifi_timeout_pasa_a_modo_ap(void) {
  HardwareWifiMock mock;
  WifiGestor wifi(mock, 10000, "Semaforo-Setup");

  mock.tiempoMs = 1000;
  wifi.iniciar("RedInalcanzable", "1234");

  mock.tiempoMs = 10999;
  TEST_ASSERT_FALSE(wifi.tick());
  TEST_ASSERT_EQUAL(EstadoWifi::CONECTANDO_STA, wifi.obtenerEstado());

  mock.tiempoMs = 11000;
  TEST_ASSERT_TRUE(wifi.tick());
  TEST_ASSERT_EQUAL(EstadoWifi::MODO_AP, wifi.obtenerEstado());
  TEST_ASSERT_EQUAL(1, mock.vecesInicioAP);
}

void test_wifi_desconexion_reintenta_sta(void) {
  HardwareWifiMock mock;
  WifiGestor wifi(mock, 10000, "Semaforo-Setup");

  wifi.iniciar("MiRed", "Clave123");
  mock.conectado = true;
  wifi.tick();
  TEST_ASSERT_EQUAL(EstadoWifi::CONECTADO_STA, wifi.obtenerEstado());

  // Se cae la conexión -> vuelve a CONECTANDO_STA y reintenta iniciarSTA
  mock.conectado = false;
  mock.tiempoMs = 2000;
  TEST_ASSERT_TRUE(wifi.tick());
  TEST_ASSERT_EQUAL(EstadoWifi::CONECTANDO_STA, wifi.obtenerEstado());
  TEST_ASSERT_EQUAL(2, mock.vecesInicioSTA);
}

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_wifi_sin_credenciales_arranca_en_modo_ap);
  RUN_TEST(test_wifi_conecta_sta_antes_del_timeout);
  RUN_TEST(test_wifi_timeout_pasa_a_modo_ap);
  RUN_TEST(test_wifi_desconexion_reintenta_sta);
  return UNITY_END();
}

#ifdef ARDUINO
void setup() {
  delay(2000);
  runUnityTests();
}
void loop() {}
#else
int main(int argc, char **argv) { return runUnityTests(); }
#endif

