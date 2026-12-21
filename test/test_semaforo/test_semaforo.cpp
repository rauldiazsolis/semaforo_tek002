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

void test_comando_next_y_set_fijan_estado_y_desactivan_auto(void) {
  SemaforoLogica semaforo(50);

  // Activar modo auto
  semaforo.ejecutarComando(parsearComando("AUTO:1"), 100);
  TEST_ASSERT_TRUE(semaforo.esModoAuto());

  // NEXT avanza ROJO -> AMARILLO y pasa a manual
  TEST_ASSERT_TRUE(semaforo.ejecutarComando(parsearComando("NEXT"), 200));
  TEST_ASSERT_EQUAL(AMARILLO, semaforo.obtenerEstado());
  TEST_ASSERT_FALSE(semaforo.esModoAuto());

  // SET:AMARILLO sobre el mismo estado no reporta cambio
  TEST_ASSERT_FALSE(
      semaforo.ejecutarComando(parsearComando("SET:AMARILLO"), 300));

  // SET:VERDE cambia estado y mantiene manual
  semaforo.ejecutarComando(parsearComando("AUTO:1"), 400);
  TEST_ASSERT_TRUE(semaforo.ejecutarComando(parsearComando("SET:VERDE"), 500));
  TEST_ASSERT_EQUAL(VERDE, semaforo.obtenerEstado());
  TEST_ASSERT_FALSE(semaforo.esModoAuto());
}

void test_modo_auto_avanza_segun_tiempos_configurados(void) {
  SemaforoLogica semaforo(50);

  // Configurar tiempos personalizados y activar automático en t=1000
  TEST_ASSERT_FALSE(
      semaforo.ejecutarComando(parsearComando("TIEMPOS:500,200,400"), 1000));
  TEST_ASSERT_FALSE(semaforo.ejecutarComando(parsearComando("AUTO:1"), 1000));
  TEST_ASSERT_TRUE(semaforo.esModoAuto());

  // Antes de 500ms en ROJO no cambia
  TEST_ASSERT_FALSE(semaforo.actualizar(1, 1499));
  TEST_ASSERT_EQUAL(ROJO, semaforo.obtenerEstado());

  // En t=1500ms (500ms transcurridos) pasa a AMARILLO
  TEST_ASSERT_TRUE(semaforo.actualizar(1, 1500));
  TEST_ASSERT_EQUAL(AMARILLO, semaforo.obtenerEstado());

  // En t=1700ms (+200ms) pasa a VERDE
  TEST_ASSERT_TRUE(semaforo.actualizar(1, 1700));
  TEST_ASSERT_EQUAL(VERDE, semaforo.obtenerEstado());

  // En t=2100ms (+400ms) vuelve a ROJO
  TEST_ASSERT_TRUE(semaforo.actualizar(1, 2100));
  TEST_ASSERT_EQUAL(ROJO, semaforo.obtenerEstado());
}

void test_boton_fisico_desactiva_modo_auto(void) {
  SemaforoLogica semaforo(50);
  semaforo.ejecutarComando(parsearComando("AUTO:1"), 0);
  TEST_ASSERT_TRUE(semaforo.esModoAuto());

  semaforo.actualizar(1, 100);
  semaforo.actualizar(0, 120);
  TEST_ASSERT_TRUE(semaforo.actualizar(0, 180));

  TEST_ASSERT_EQUAL(AMARILLO, semaforo.obtenerEstado());
  TEST_ASSERT_FALSE(semaforo.esModoAuto());
}

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_estado_inicial_es_rojo);
  RUN_TEST(test_ignora_ruido_menor_al_debounce);
  RUN_TEST(test_cambia_ciclo_completo_con_pulsaciones_validas);
  RUN_TEST(test_comando_next_y_set_fijan_estado_y_desactivan_auto);
  RUN_TEST(test_modo_auto_avanza_segun_tiempos_configurados);
  RUN_TEST(test_boton_fisico_desactiva_modo_auto);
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
