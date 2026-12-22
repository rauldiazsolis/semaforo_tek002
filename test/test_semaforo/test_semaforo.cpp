#include "semaforo/semaforo_logica.h"
#ifdef ARDUINO
#include <Arduino.h>
#endif
#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

void test_estado_inicial_es_rojo_y_manual(void) {
  SemaforoLogica semaforo;
  TEST_ASSERT_EQUAL(ROJO, semaforo.obtenerEstado());
  TEST_ASSERT_EQUAL_STRING("ROJO (Detenerse)", semaforo.obtenerNombreEstado());
  TEST_ASSERT_FALSE(semaforo.esModoAuto());
}

void test_comando_next_y_set_fijan_estado_y_desactivan_auto(void) {
  SemaforoLogica semaforo;

  semaforo.ejecutarComando(parsearComando("AUTO:1"), 100);
  TEST_ASSERT_TRUE(semaforo.esModoAuto());

  // NEXT avanza ROJO -> AMARILLO y pasa a manual
  TEST_ASSERT_TRUE(semaforo.ejecutarComando(parsearComando("NEXT"), 200));
  TEST_ASSERT_EQUAL(AMARILLO, semaforo.obtenerEstado());
  TEST_ASSERT_FALSE(semaforo.esModoAuto());

  // SET:AMARILLO sobre el mismo estado no reporta cambio
  TEST_ASSERT_FALSE(
      semaforo.ejecutarComando(parsearComando("SET:AMARILLO"), 300));

  // SET:VERDE cambia estado y desactiva modo auto
  semaforo.ejecutarComando(parsearComando("AUTO:1"), 400);
  TEST_ASSERT_TRUE(semaforo.ejecutarComando(parsearComando("SET:VERDE"), 500));
  TEST_ASSERT_EQUAL(VERDE, semaforo.obtenerEstado());
  TEST_ASSERT_FALSE(semaforo.esModoAuto());
}

void test_modo_auto_avanza_segun_tiempos_configurados(void) {
  SemaforoLogica semaforo;

  // Configurar tiempos personalizados y activar automático en t=1000
  TEST_ASSERT_FALSE(
      semaforo.ejecutarComando(parsearComando("TIEMPOS:500,200,400"), 1000));
  TEST_ASSERT_FALSE(semaforo.ejecutarComando(parsearComando("AUTO:1"), 1000));
  TEST_ASSERT_TRUE(semaforo.esModoAuto());

  // Antes de 500ms en ROJO no cambia
  TEST_ASSERT_FALSE(semaforo.actualizar(1499));
  TEST_ASSERT_EQUAL(ROJO, semaforo.obtenerEstado());

  // En t=1500ms (500ms transcurridos) pasa a AMARILLO
  TEST_ASSERT_TRUE(semaforo.actualizar(1500));
  TEST_ASSERT_EQUAL(AMARILLO, semaforo.obtenerEstado());

  // En t=1700ms (+200ms) pasa a VERDE
  TEST_ASSERT_TRUE(semaforo.actualizar(1700));
  TEST_ASSERT_EQUAL(VERDE, semaforo.obtenerEstado());

  // En t=2100ms (+400ms) vuelve a ROJO
  TEST_ASSERT_TRUE(semaforo.actualizar(2100));
  TEST_ASSERT_EQUAL(ROJO, semaforo.obtenerEstado());
}

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_estado_inicial_es_rojo_y_manual);
  RUN_TEST(test_comando_next_y_set_fijan_estado_y_desactivan_auto);
  RUN_TEST(test_modo_auto_avanza_segun_tiempos_configurados);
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
