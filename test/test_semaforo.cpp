#include "semaforo/semaforo_logica.h"
#ifdef ARDUINO
#include <Arduino.h>
#endif
#include <unity.h>

// Se ejecuta antes de cada test
void setUp(void) {}

// Se ejecuta después de cada test
void tearDown(void) {}

void test_estado_inicial_es_rojo(void) {
  SemaforoLogica semaforo(50);
  TEST_ASSERT_EQUAL(ROJO, semaforo.obtenerEstado());
  TEST_ASSERT_EQUAL_STRING("ROJO (Detenerse)", semaforo.obtenerNombreEstado());
}

void test_ignora_ruido_menor_al_debounce(void) {
  SemaforoLogica semaforo(50);

  // t=0: estado estable en HIGH (1)
  semaforo.actualizar(1, 0);

  // t=10ms: baja a LOW (0) por ruido
  TEST_ASSERT_FALSE(semaforo.actualizar(0, 10));

  // t=30ms: sigue en LOW (solo pasaron 20ms desde el cambio, < 50ms)
  TEST_ASSERT_FALSE(semaforo.actualizar(0, 30));

  // t=40ms: vuelve a HIGH (1) -> fue un rebote, no debe cambiar de estado
  TEST_ASSERT_FALSE(semaforo.actualizar(1, 40));
  TEST_ASSERT_EQUAL(ROJO, semaforo.obtenerEstado());
}

void test_cambia_ciclo_completo_con_pulsaciones_validas(void) {
  SemaforoLogica semaforo(50);

  // Pulsación 1: ROJO -> AMARILLO
  semaforo.actualizar(1, 0);
  semaforo.actualizar(0, 10);                   // empieza presión en t=10
  TEST_ASSERT_TRUE(semaforo.actualizar(0, 65)); // >50ms estable -> cambia!
  TEST_ASSERT_EQUAL(AMARILLO, semaforo.obtenerEstado());

  // Soltar botón (vuelve a HIGH y estabiliza)
  semaforo.actualizar(1, 100);
  semaforo.actualizar(1, 160);

  // Pulsación 2: AMARILLO -> VERDE
  semaforo.actualizar(0, 200);
  TEST_ASSERT_TRUE(semaforo.actualizar(0, 255));
  TEST_ASSERT_EQUAL(VERDE, semaforo.obtenerEstado());

  // Soltar botón
  semaforo.actualizar(1, 300);
  semaforo.actualizar(1, 360);

  // Pulsación 3: VERDE -> ROJO (cierra el ciclo)
  semaforo.actualizar(0, 400);
  TEST_ASSERT_TRUE(semaforo.actualizar(0, 455));
  TEST_ASSERT_EQUAL(ROJO, semaforo.obtenerEstado());
}

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_estado_inicial_es_rojo);
  RUN_TEST(test_ignora_ruido_menor_al_debounce);
  RUN_TEST(test_cambia_ciclo_completo_con_pulsaciones_validas);
  return UNITY_END();
}

#ifdef ARDUINO
void setup() {
  delay(2000); // Pausa breve para que el monitor serie de PlatformIO se conecte
  runUnityTests();
}

void loop() {}
#else
int main(int argc, char **argv) { return runUnityTests(); }
#endif
