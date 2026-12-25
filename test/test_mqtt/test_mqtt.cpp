#include "mqtt/ha_discovery.h"
#include "mqtt/mqtt_comando.h"
#ifdef ARDUINO
#include <Arduino.h>
#endif
#include <cstring>
#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

void test_parsear_comando_mqtt_valido(void) {
  ComandoMqttConfig cmd =
      parsearComandoMqtt("MQTT:mqtt.contax.ar,8883,semaforo1,ClaveSegura123");
  TEST_ASSERT_TRUE(cmd.valido);
  TEST_ASSERT_FALSE(cmd.limpiar);
  TEST_ASSERT_EQUAL_STRING("mqtt.contax.ar", cmd.host);
  TEST_ASSERT_EQUAL_UINT16(8883, cmd.puerto);
  TEST_ASSERT_EQUAL_STRING("semaforo1", cmd.usuario);
  TEST_ASSERT_EQUAL_STRING("ClaveSegura123", cmd.clave);
}

void test_parsear_comando_mqtt_clear(void) {
  ComandoMqttConfig cmd = parsearComandoMqtt("MQTT:CLEAR");
  TEST_ASSERT_TRUE(cmd.valido);
  TEST_ASSERT_TRUE(cmd.limpiar);
}

void test_parsear_comando_mqtt_rechaza_invalidos(void) {
  TEST_ASSERT_FALSE(parsearComandoMqtt(nullptr).valido);
  TEST_ASSERT_FALSE(parsearComandoMqtt("").valido);
  TEST_ASSERT_FALSE(parsearComandoMqtt("MQTT:").valido);
  TEST_ASSERT_FALSE(parsearComandoMqtt("MQTT:host,8883,user").valido);
  TEST_ASSERT_FALSE(parsearComandoMqtt("MQTT:,8883,user,pass").valido);
  TEST_ASSERT_FALSE(parsearComandoMqtt("MQTT:host,0,user,pass").valido);
  TEST_ASSERT_FALSE(parsearComandoMqtt("MQTT:host,70000,user,pass").valido);
  TEST_ASSERT_FALSE(parsearComandoMqtt("MQTT:host,abc,user,pass").valido);
  TEST_ASSERT_FALSE(parsearComandoMqtt("MQTT:host,8883,,pass").valido);
  TEST_ASSERT_FALSE(parsearComandoMqtt("MQTT:host,8883,user,").valido);
  TEST_ASSERT_FALSE(parsearComandoMqtt("mqtt:host,8883,user,pass").valido);
}

void test_ha_discovery_topicos_y_payloads(void) {
  char topico[96] = {0};
  char payload[512] = {0};

  TEST_ASSERT_TRUE(formatearTopicoDiscoveryHA("select", "semaforo-e10f",
                                              "estado", topico, sizeof(topico)));
  TEST_ASSERT_EQUAL_STRING("homeassistant/select/semaforo-e10f/estado/config",
                           topico);

  TEST_ASSERT_TRUE(formatearTopicoDiscoveryHA("switch", "semaforo-e10f", "auto",
                                              topico, sizeof(topico)));
  TEST_ASSERT_EQUAL_STRING("homeassistant/switch/semaforo-e10f/auto/config",
                           topico);

  TEST_ASSERT_TRUE(construirDiscoveryEstadoJson("peky", "semaforo-e10f",
                                                payload, sizeof(payload)));
  TEST_ASSERT_NOT_NULL(std::strstr(payload, "\"unique_id\":\"semaforo-e10f_estado\""));
  TEST_ASSERT_NOT_NULL(std::strstr(
      payload, "dispositivos/peky/semaforo-e10f/semaforo/estado"));
  TEST_ASSERT_NOT_NULL(std::strstr(
      payload, "dispositivos/peky/semaforo-e10f/semaforo/comando"));
  TEST_ASSERT_NOT_NULL(std::strstr(
      payload, "dispositivos/peky/semaforo-e10f/semaforo/disponibilidad"));
  TEST_ASSERT_NOT_NULL(std::strstr(payload, "NOCTURNO"));

  TEST_ASSERT_TRUE(construirDiscoveryAutoJson("peky", "semaforo-e10f", payload,
                                              sizeof(payload)));
  TEST_ASSERT_NOT_NULL(std::strstr(payload, "\"unique_id\":\"semaforo-e10f_auto\""));
  TEST_ASSERT_NOT_NULL(std::strstr(payload, "\"payload_on\":\"AUTO:1\""));
  TEST_ASSERT_NOT_NULL(std::strstr(payload, "\"payload_off\":\"AUTO:0\""));

  char chico[32] = {0};
  TEST_ASSERT_FALSE(
      construirDiscoveryEstadoJson("peky", "semaforo-e10f", chico, sizeof(chico)));
  TEST_ASSERT_FALSE(
      construirDiscoveryAutoJson("", "semaforo-e10f", payload, sizeof(payload)));
}

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_parsear_comando_mqtt_valido);
  RUN_TEST(test_parsear_comando_mqtt_clear);
  RUN_TEST(test_parsear_comando_mqtt_rechaza_invalidos);
  RUN_TEST(test_ha_discovery_topicos_y_payloads);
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

