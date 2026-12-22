#include "entrada/boton.h"
#ifdef ARDUINO
#include <Arduino.h>
#endif
#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

void test_boton_ignora_ruido_menor_al_debounce(void) {
  Boton boton(25, 220, 3000);

  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 0));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(0, 10));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(0, 30));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 40));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 500));
}

void test_boton_detecta_click_simple_al_soltar_y_vencer_ventana(void) {
  Boton boton(25, 220, 3000);

  // Presiona en t=10 -> estabiliza en t=40 (aún no emite click)
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 0));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(0, 10));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(0, 40));

  // Suelta en t=80 -> estabiliza en t=110 (inicia ventana de 220ms)
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 80));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 110));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 329));

  // Al vencer ventana (110 + 220 = 330) emite CLICK_SIMPLE
  TEST_ASSERT_EQUAL(EventoBoton::CLICK_SIMPLE, boton.actualizar(1, 330));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 600));
}

void test_boton_detecta_doble_click_al_soltar_segundo_click(void) {
  Boton boton(25, 220, 3000);

  // Primer click corto: presiona en t=10..40, suelta en t=80..110
  boton.actualizar(1, 0);
  boton.actualizar(0, 10);
  boton.actualizar(0, 40);
  boton.actualizar(1, 80);
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 110));

  // Segundo click corto: presiona en t=150..180, suelta en t=220..250 (< 110+220)
  boton.actualizar(0, 150);
  boton.actualizar(0, 180);
  boton.actualizar(1, 220);
  TEST_ASSERT_EQUAL(EventoBoton::DOBLE_CLICK, boton.actualizar(1, 250));

  // No debe emitir un CLICK_SIMPLE residual después
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 700));
}

void test_boton_detecta_long_click_sin_emitir_click_al_soltar(void) {
  Boton boton(25, 220, 3000);

  // Presiona en t=10 -> estabiliza en t=40
  boton.actualizar(1, 0);
  boton.actualizar(0, 10);
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(0, 40));

  // Antes de 3000ms (t=3039) no dispara
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(0, 3039));

  // Al cumplir 3000ms (40 + 3000 = 3040) emite LONG_CLICK al instante
  TEST_ASSERT_EQUAL(EventoBoton::LONG_CLICK, boton.actualizar(0, 3040));

  // Seguir presionado o soltar después NO debe emitir otro evento ni CLICK_SIMPLE
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(0, 3500));
  boton.actualizar(1, 3600);
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 3650));
  TEST_ASSERT_EQUAL(EventoBoton::NINGUNO, boton.actualizar(1, 4200));
}

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_boton_ignora_ruido_menor_al_debounce);
  RUN_TEST(test_boton_detecta_click_simple_al_soltar_y_vencer_ventana);
  RUN_TEST(test_boton_detecta_doble_click_al_soltar_segundo_click);
  RUN_TEST(test_boton_detecta_long_click_sin_emitir_click_al_soltar);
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
