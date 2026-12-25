#include "app/identidad_dispositivo.h"
#ifdef ARDUINO
#include <Arduino.h>
#endif
#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

void test_formatear_device_id_y_nombre_ap(void) {
  const uint8_t mac[6] = {0xAA, 0xBB, 0xCC, 0xDD, 0xE1, 0x0F};
  char id[24] = {0};
  char ap[24] = {0};

  TEST_ASSERT_TRUE(formatearDeviceId(mac, id, sizeof(id)));
  TEST_ASSERT_EQUAL_STRING("semaforo-e10f", id);

  TEST_ASSERT_TRUE(formatearNombreAp(mac, ap, sizeof(ap)));
  TEST_ASSERT_EQUAL_STRING("Semaforo-E10F", ap);
}

void test_formatear_topico_mqtt(void) {
  char topico[128] = {0};
  TEST_ASSERT_TRUE(formatearTopicoMqtt("raul", "semaforo-e10f", "estado",
                                       topico, sizeof(topico)));
  TEST_ASSERT_EQUAL_STRING("dispositivos/raul/semaforo-e10f/semaforo/estado",
                           topico);
}

void test_identidad_rechaza_buffers_chicos_o_nulos(void) {
  const uint8_t mac[6] = {0xAA, 0xBB, 0xCC, 0xDD, 0xE1, 0x0F};
  char chico[8] = {0};

  TEST_ASSERT_FALSE(formatearDeviceId(nullptr, chico, sizeof(chico)));
  TEST_ASSERT_FALSE(formatearDeviceId(mac, chico, sizeof(chico)));
  TEST_ASSERT_FALSE(formatearNombreAp(mac, chico, sizeof(chico)));
  TEST_ASSERT_FALSE(formatearTopicoMqtt("", "semaforo-e10f", "estado", chico,
                                        sizeof(chico)));
  TEST_ASSERT_FALSE(formatearTopicoMqtt("raul", "semaforo-e10f", "estado",
                                        chico, sizeof(chico)));
}

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_formatear_device_id_y_nombre_ap);
  RUN_TEST(test_formatear_topico_mqtt);
  RUN_TEST(test_identidad_rechaza_buffers_chicos_o_nulos);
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

