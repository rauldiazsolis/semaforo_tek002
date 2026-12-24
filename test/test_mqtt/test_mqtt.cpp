#include "mqtt/mqtt_comando.h"
#ifdef ARDUINO
#include <Arduino.h>
#endif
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

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_parsear_comando_mqtt_valido);
  RUN_TEST(test_parsear_comando_mqtt_clear);
  RUN_TEST(test_parsear_comando_mqtt_rechaza_invalidos);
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

