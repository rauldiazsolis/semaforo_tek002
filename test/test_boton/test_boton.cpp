#include "semaforo/boton_debounce.h"
#ifdef ARDUINO
#include <Arduino.h>
#endif
#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

void test_boton_ignora_ruido_menor_al_debounce(void) {
  BotonDebounce boton(50);

  TEST_ASSERT_FALSE(boton.actualizar(1, 0));
  TEST_ASSERT_FALSE(boton.actualizar(0, 10));
  TEST_ASSERT_FALSE(boton.actualizar(0, 30));
  TEST_ASSERT_FALSE(boton.actualizar(1, 40));
}

void test_boton_detecta_solo_flanco_descendente_valido(void) {
  BotonDebounce boton(50);

  // Reposo HIGH -> LOW sostenido > 50ms -> detecta pulsación una sola vez
  TEST_ASSERT_FALSE(boton.actualizar(1, 0));
  TEST_ASSERT_FALSE(boton.actualizar(0, 10));
  TEST_ASSERT_TRUE(boton.actualizar(0, 65));

  // Sigue presionado -> no vuelve a disparar
  TEST_ASSERT_FALSE(boton.actualizar(0, 90));

  // Suelta el botón (flanco ascendente) -> no dispara
  TEST_ASSERT_FALSE(boton.actualizar(1, 100));
  TEST_ASSERT_FALSE(boton.actualizar(1, 160));

  // Segunda pulsación válida -> dispara
  TEST_ASSERT_FALSE(boton.actualizar(0, 200));
  TEST_ASSERT_TRUE(boton.actualizar(0, 255));
}

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_boton_ignora_ruido_menor_al_debounce);
  RUN_TEST(test_boton_detecta_solo_flanco_descendente_valido);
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

