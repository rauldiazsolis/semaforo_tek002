#include "semaforo/semaforo_config.h"
#ifdef ARDUINO
#include <Arduino.h>
#endif
#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

void test_config_valores_por_defecto(void) {
  ConfigSemaforo cfg;
  TEST_ASSERT_FALSE(cfg.tieneWifi());
  TEST_ASSERT_TRUE(cfg.esValida());
  TEST_ASSERT_EQUAL_UINT32(1500, cfg.tiempoRojoMs);
  TEST_ASSERT_EQUAL_UINT32(1000, cfg.tiempoAmarilloMs);
  TEST_ASSERT_EQUAL_UINT32(1500, cfg.tiempoVerdeMs);
  TEST_ASSERT_FALSE(cfg.modoAuto);
  TEST_ASSERT_TRUE(cfg.estado == EstadoSemaforo::ROJO);
}

void test_config_establecer_wifi_y_truncado_seguro(void) {
  ConfigSemaforo cfg;
  cfg.establecerWifi("MiRed", "Clave123");
  TEST_ASSERT_TRUE(cfg.tieneWifi());
  TEST_ASSERT_EQUAL_STRING("MiRed", cfg.ssid);
  TEST_ASSERT_EQUAL_STRING("Clave123", cfg.password);

  // SSID mayor a 32 caracteres debe truncarse sin desbordar
  cfg.establecerWifi("12345678901234567890123456789012345", nullptr);
  TEST_ASSERT_EQUAL(32, std::strlen(cfg.ssid));
  TEST_ASSERT_EQUAL_STRING("", cfg.password);
}

void test_config_validacion_rechaza_tiempos_cero_o_estado_invalido(void) {
  ConfigSemaforo cfg;
  cfg.tiempoRojoMs = 0;
  TEST_ASSERT_FALSE(cfg.esValida());

  cfg.tiempoRojoMs = 1500;
  cfg.estado = EstadoSemaforo::NOCTURNO;
  TEST_ASSERT_TRUE(cfg.esValida());

  cfg.estado = static_cast<EstadoSemaforo>(99);
  TEST_ASSERT_FALSE(cfg.esValida());
}

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_config_valores_por_defecto);
  RUN_TEST(test_config_establecer_wifi_y_truncado_seguro);
  RUN_TEST(test_config_validacion_rechaza_tiempos_cero_o_estado_invalido);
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

