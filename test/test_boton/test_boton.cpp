#include "semaforo/boton_debounce.h"
#ifdef ARDUINO
#include <Arduino.h>
#endif
#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

void test_boton_ignora_ruido_menor_al_debounce(void) {
  BotonDebounce boton(50, 300);

  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 0));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(0, 10));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(0, 30));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 40));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 500));
}

void test_boton_detecta_click_simple_al_vencer_ventana(void) {
  BotonDebounce boton(50, 300);

  // Pulsación válida en t=65
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 0));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(0, 10));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(0, 65));

  // Suelta en t=100; antes de t=365 aún espera posible segundo click
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 100));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 364));

  // Al vencer la ventana de 300ms (t=365) emite CLICK_SIMPLE
  TEST_ASSERT_EQUAL(EventoBoton::CLICK_SIMPLE, boton.actualizar(1, 365));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 500));
}

void test_boton_detecta_doble_click_dentro_de_ventana(void) {
  BotonDebounce boton(50, 300);

  // Primer click en t=65
  boton.actualizar(1, 0);
  boton.actualizar(0, 10);
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(0, 65));

  // Suelta en t=100 y estabiliza en t=160
  boton.actualizar(1, 100);
  boton.actualizar(1, 160);

  // Segundo click en t=255 (dentro de los 300ms desde t=65) -> DOBLE_CLICK
  boton.actualizar(0, 200);
  TEST_ASSERT_EQUAL(EventoBoton::DOBLE_CLICK, boton.actualizar(0, 255));

  // No debe emitir un CLICK_SIMPLE residual después
  boton.actualizar(1, 300);
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 700));
}

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_boton_ignora_ruido_menor_al_debounce);
  RUN_TEST(test_boton_detecta_click_simple_al_vencer_ventana);
  RUN_TEST(test_boton_detecta_doble_click_dentro_de_ventana);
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
