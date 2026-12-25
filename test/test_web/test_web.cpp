#include "web/web_protocolo.h"
#ifdef ARDUINO
#include <Arduino.h>
#endif
#include <cstring>
#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

void test_serializar_estado_json(void) {
  char buffer[200] = {0};
  bool ok = serializarEstadoJson(buffer, sizeof(buffer), EstadoSemaforo::AMARILLO, true, 1500,
                                 1000, 2000, EstadoWifi::CONECTADO_STA);

  TEST_ASSERT_TRUE(ok);
  TEST_ASSERT_EQUAL_STRING(
      "{\"estado\":\"AMARILLO\",\"modoAuto\":true,\"tiempos\":{\"rojo\":1500,"
      "\"amarillo\":1000,\"verde\":2000},\"wifi\":\"CONECTADO_STA\"}",
      buffer);
}

void test_serializar_estado_json_falla_si_buffer_chico(void) {
  char buffer[16] = {0};
  bool ok = serializarEstadoJson(buffer, sizeof(buffer), EstadoSemaforo::ROJO, false, 1500,
                                 1000, 1500, EstadoWifi::MODO_AP);
  TEST_ASSERT_FALSE(ok);
}

void test_serializar_config_json_oculta_password(void) {
  ConfigSemaforo cfg;
  cfg.establecerWifi("MiRedLocal", "SecretoSuperPrivado");
  cfg.tiempoRojoMs = 2000;
  cfg.tiempoAmarilloMs = 800;
  cfg.tiempoVerdeMs = 3000;

  char buffer[160] = {0};
  bool ok = serializarConfigJson(buffer, sizeof(buffer), cfg);

  TEST_ASSERT_TRUE(ok);
  TEST_ASSERT_EQUAL_STRING(
      "{\"rojo\":2000,\"amarillo\":800,\"verde\":3000,\"ssid\":\"MiRedLocal\"}",
      buffer);
  TEST_ASSERT_NULL(std::strstr(buffer, "SecretoSuperPrivado"));
}

void test_validar_config_web_actualiza_tiempos_sin_tocar_wifi(void) {
  ConfigSemaforo cfg;
  cfg.establecerWifi("RedExistente", "Clave123");
  bool cambioWifi = true;

  bool ok = validarYAplicarConfigWeb("2500", "900", "1800", "", "", cfg,
                                     cambioWifi);

  TEST_ASSERT_TRUE(ok);
  TEST_ASSERT_FALSE(cambioWifi);
  TEST_ASSERT_EQUAL_UINT32(2500, cfg.tiempoRojoMs);
  TEST_ASSERT_EQUAL_UINT32(900, cfg.tiempoAmarilloMs);
  TEST_ASSERT_EQUAL_UINT32(1800, cfg.tiempoVerdeMs);
  TEST_ASSERT_EQUAL_STRING("RedExistente", cfg.ssid);
  TEST_ASSERT_EQUAL_STRING("Clave123", cfg.password);
}

void test_validar_config_web_con_nuevo_wifi(void) {
  ConfigSemaforo cfg;
  bool cambioWifi = false;

  bool ok = validarYAplicarConfigWeb("1200", "500", "1200", "NuevaRed",
                                     "NuevaClave", cfg, cambioWifi);

  TEST_ASSERT_TRUE(ok);
  TEST_ASSERT_TRUE(cambioWifi);
  TEST_ASSERT_EQUAL_STRING("NuevaRed", cfg.ssid);
  TEST_ASSERT_EQUAL_STRING("NuevaClave", cfg.password);
}

void test_validar_config_web_rechaza_tiempos_invalidos_sin_mutar(void) {
  ConfigSemaforo cfg;
  cfg.tiempoRojoMs = 1500;
  bool cambioWifi = false;

  TEST_ASSERT_FALSE(validarYAplicarConfigWeb("0", "1000", "1500", "Red", "123",
                                             cfg, cambioWifi));
  TEST_ASSERT_FALSE(validarYAplicarConfigWeb("abc", "1000", "1500", nullptr,
                                             nullptr, cfg, cambioWifi));
  TEST_ASSERT_FALSE(validarYAplicarConfigWeb(
      "1500", "1000", "1500", "123456789012345678901234567890123", "123", cfg,
      cambioWifi));

  TEST_ASSERT_EQUAL_UINT32(1500, cfg.tiempoRojoMs);
  TEST_ASSERT_FALSE(cfg.tieneWifi());
}

void test_parsear_comando_web_auth(void) {
  ComandoWebAuth ok = parsearComandoWebAuth("WEB:admin,Clave123");
  TEST_ASSERT_TRUE(ok.valido);
  TEST_ASSERT_FALSE(ok.limpiar);
  TEST_ASSERT_EQUAL_STRING("admin", ok.usuario);
  TEST_ASSERT_EQUAL_STRING("Clave123", ok.clave);

  ComandoWebAuth clr = parsearComandoWebAuth("WEB:CLEAR");
  TEST_ASSERT_TRUE(clr.valido);
  TEST_ASSERT_TRUE(clr.limpiar);

  TEST_ASSERT_FALSE(parsearComandoWebAuth(nullptr).valido);
  TEST_ASSERT_FALSE(parsearComandoWebAuth("").valido);
  TEST_ASSERT_FALSE(parsearComandoWebAuth("WEB:").valido);
  TEST_ASSERT_FALSE(parsearComandoWebAuth("WEB:admin").valido);
  TEST_ASSERT_FALSE(parsearComandoWebAuth("WEB:,Clave123").valido);
  TEST_ASSERT_FALSE(parsearComandoWebAuth("WEB:admin,").valido);
  TEST_ASSERT_FALSE(parsearComandoWebAuth("web:admin,Clave123").valido);
}

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_serializar_estado_json);
  RUN_TEST(test_serializar_estado_json_falla_si_buffer_chico);
  RUN_TEST(test_serializar_config_json_oculta_password);
  RUN_TEST(test_validar_config_web_actualiza_tiempos_sin_tocar_wifi);
  RUN_TEST(test_validar_config_web_con_nuevo_wifi);
  RUN_TEST(test_validar_config_web_rechaza_tiempos_invalidos_sin_mutar);
  RUN_TEST(test_parsear_comando_web_auth);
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

