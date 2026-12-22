#include "wifi/wifi_comando.h"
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
  int vecesDetenerAP = 0;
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

  void detenerAP() override { vecesDetenerAP++; }

  unsigned long tiempoActualMs() override { return tiempoMs; }
};

void setUp(void) {}
void tearDown(void) {}

void test_wifi_sin_credenciales_queda_inactivo_sin_ap_automatico(void) {
  HardwareWifiMock mock;
  WifiGestor wifi(mock, 10000, "Semaforo-Setup", 15000);

  wifi.iniciar("", "");

  TEST_ASSERT_EQUAL(EstadoWifi::INACTIVO, wifi.obtenerEstado());
  TEST_ASSERT_EQUAL(0, mock.vecesInicioAP);
  TEST_ASSERT_EQUAL(0, mock.vecesInicioSTA);
}

void test_wifi_conecta_sta_antes_del_timeout(void) {
  HardwareWifiMock mock;
  WifiGestor wifi(mock, 10000, "Semaforo-Setup", 15000);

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

void test_wifi_timeout_pasa_a_inactivo_y_reintenta_sta_sin_ap(void) {
  HardwareWifiMock mock;
  WifiGestor wifi(mock, 10000, "Semaforo-Setup", 15000);

  mock.tiempoMs = 1000;
  wifi.iniciar("RedInalcanzable", "1234");

  mock.tiempoMs = 10999;
  TEST_ASSERT_FALSE(wifi.tick());
  TEST_ASSERT_EQUAL(EstadoWifi::CONECTANDO_STA, wifi.obtenerEstado());

  // Al vencer timeout (11000ms), pasa a INACTIVO sin abrir AP
  mock.tiempoMs = 11000;
  TEST_ASSERT_TRUE(wifi.tick());
  TEST_ASSERT_EQUAL(EstadoWifi::INACTIVO, wifi.obtenerEstado());
  TEST_ASSERT_EQUAL(0, mock.vecesInicioAP);

  // Al vencer intervalo de reintento (11000 + 15000 = 26000), vuelve a STA
  mock.tiempoMs = 26000;
  TEST_ASSERT_TRUE(wifi.tick());
  TEST_ASSERT_EQUAL(EstadoWifi::CONECTANDO_STA, wifi.obtenerEstado());
  TEST_ASSERT_EQUAL(2, mock.vecesInicioSTA);
}

void test_wifi_forzar_modo_ap_solo_por_intencion(void) {
  HardwareWifiMock mock;
  WifiGestor wifi(mock, 10000, "Semaforo-Setup", 15000);

  wifi.iniciar("", "");
  TEST_ASSERT_EQUAL(EstadoWifi::INACTIVO, wifi.obtenerEstado());

  wifi.forzarModoAP();
  TEST_ASSERT_EQUAL(EstadoWifi::MODO_AP, wifi.obtenerEstado());
  TEST_ASSERT_EQUAL(1, mock.vecesInicioAP);
  TEST_ASSERT_EQUAL_STRING("Semaforo-Setup", mock.ultimoSsidAP);
}

void test_wifi_alternar_ap_sale_a_inactivo_o_reintenta_sta(void) {
  HardwareWifiMock mock;
  WifiGestor wifi(mock, 10000, "Semaforo-Setup", 15000);

  // Sin SSID: alternar entra a MODO_AP y segundo alternar apaga AP -> INACTIVO
  wifi.iniciar("", "");
  wifi.alternarModoAP();
  TEST_ASSERT_EQUAL(EstadoWifi::MODO_AP, wifi.obtenerEstado());
  wifi.alternarModoAP();
  TEST_ASSERT_EQUAL(EstadoWifi::INACTIVO, wifi.obtenerEstado());
  TEST_ASSERT_EQUAL(1, mock.vecesDetenerAP);

  // Con SSID: segundo alternar apaga AP y vuelve a CONECTANDO_STA
  wifi.iniciar("MiRed", "Clave123");
  wifi.alternarModoAP();
  TEST_ASSERT_EQUAL(EstadoWifi::MODO_AP, wifi.obtenerEstado());
  wifi.alternarModoAP();
  TEST_ASSERT_EQUAL(EstadoWifi::CONECTANDO_STA, wifi.obtenerEstado());
  TEST_ASSERT_EQUAL(2, mock.vecesDetenerAP);
  TEST_ASSERT_EQUAL(2, mock.vecesInicioSTA);
}

void test_wifi_desconexion_reintenta_sta(void) {
  HardwareWifiMock mock;
  WifiGestor wifi(mock, 10000, "Semaforo-Setup", 15000);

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

void test_parsear_comando_wifi_valido_y_red_abierta(void) {
  char ssid[33] = {0};
  char pass[65] = {0};

  TEST_ASSERT_TRUE(parsearComandoWifi("WIFI:MiCasa,Clave123", ssid,
                                      sizeof(ssid), pass, sizeof(pass)));
  TEST_ASSERT_EQUAL_STRING("MiCasa", ssid);
  TEST_ASSERT_EQUAL_STRING("Clave123", pass);

  TEST_ASSERT_TRUE(parsearComandoWifi("WIFI:RedAbierta,", ssid, sizeof(ssid),
                                      pass, sizeof(pass)));
  TEST_ASSERT_EQUAL_STRING("RedAbierta", ssid);
  TEST_ASSERT_EQUAL_STRING("", pass);
}

void test_parsear_comando_wifi_rechaza_formatos_invalidos(void) {
  char ssid[33] = {0};
  char pass[65] = {0};

  TEST_ASSERT_FALSE(
      parsearComandoWifi(nullptr, ssid, sizeof(ssid), pass, sizeof(pass)));
  TEST_ASSERT_FALSE(parsearComandoWifi("wifi:MiRed,123", ssid, sizeof(ssid),
                                       pass, sizeof(pass)));
  TEST_ASSERT_FALSE(parsearComandoWifi("WIFI:SinComa", ssid, sizeof(ssid), pass,
                                       sizeof(pass)));
  TEST_ASSERT_FALSE(
      parsearComandoWifi("WIFI:,Clave", ssid, sizeof(ssid), pass, sizeof(pass)));
  TEST_ASSERT_FALSE(parsearComandoWifi(
      "WIFI:123456789012345678901234567890123,Clave", ssid, sizeof(ssid), pass,
      sizeof(pass)));
}

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_wifi_sin_credenciales_queda_inactivo_sin_ap_automatico);
  RUN_TEST(test_wifi_conecta_sta_antes_del_timeout);
  RUN_TEST(test_wifi_timeout_pasa_a_inactivo_y_reintenta_sta_sin_ap);
  RUN_TEST(test_wifi_forzar_modo_ap_solo_por_intencion);
  RUN_TEST(test_wifi_alternar_ap_sale_a_inactivo_o_reintenta_sta);
  RUN_TEST(test_wifi_desconexion_reintenta_sta);
  RUN_TEST(test_parsear_comando_wifi_valido_y_red_abierta);
  RUN_TEST(test_parsear_comando_wifi_rechaza_formatos_invalidos);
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
