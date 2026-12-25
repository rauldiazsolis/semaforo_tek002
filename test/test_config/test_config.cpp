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

void test_config_mqtt_establecer_limpiar_y_validar(void) {
  ConfigSemaforo cfg;
  TEST_ASSERT_FALSE(cfg.tieneMqtt());

  cfg.establecerMqtt("mqtt.contax.ar", 8883, "semaforo1", "claveSegura");
  TEST_ASSERT_TRUE(cfg.tieneMqtt());
  TEST_ASSERT_TRUE(cfg.esValida());
  TEST_ASSERT_EQUAL_STRING("mqtt.contax.ar", cfg.mqttHost);
  TEST_ASSERT_EQUAL_UINT16(8883, cfg.mqttPuerto);
  TEST_ASSERT_EQUAL_STRING("semaforo1", cfg.mqttUsuario);
  TEST_ASSERT_EQUAL_STRING("claveSegura", cfg.mqttClave);

  // Puerto 0 invalida la config si hay host
  cfg.mqttPuerto = 0;
  TEST_ASSERT_FALSE(cfg.tieneMqtt());
  TEST_ASSERT_FALSE(cfg.esValida());

  cfg.limpiarMqtt();
  TEST_ASSERT_FALSE(cfg.tieneMqtt());
  TEST_ASSERT_TRUE(cfg.esValida());
  TEST_ASSERT_EQUAL_STRING("", cfg.mqttHost);
  TEST_ASSERT_EQUAL_UINT16(8883, cfg.mqttPuerto);
  TEST_ASSERT_EQUAL_STRING("", cfg.mqttUsuario);
  TEST_ASSERT_EQUAL_STRING("", cfg.mqttClave);
}

void test_config_web_auth_establecer_y_limpiar(void) {
  ConfigSemaforo cfg;
  TEST_ASSERT_FALSE(cfg.tieneWebAuth());

  cfg.establecerWebAuth("admin", "ClaveWeb123");
  TEST_ASSERT_TRUE(cfg.tieneWebAuth());
  TEST_ASSERT_EQUAL_STRING("admin", cfg.webUsuario);
  TEST_ASSERT_EQUAL_STRING("ClaveWeb123", cfg.webClave);

  cfg.limpiarWebAuth();
  TEST_ASSERT_FALSE(cfg.tieneWebAuth());
  TEST_ASSERT_EQUAL_STRING("", cfg.webUsuario);
  TEST_ASSERT_EQUAL_STRING("", cfg.webClave);
}

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_config_valores_por_defecto);
  RUN_TEST(test_config_establecer_wifi_y_truncado_seguro);
  RUN_TEST(test_config_validacion_rechaza_tiempos_cero_o_estado_invalido);
  RUN_TEST(test_config_mqtt_establecer_limpiar_y_validar);
  RUN_TEST(test_config_web_auth_establecer_y_limpiar);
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

