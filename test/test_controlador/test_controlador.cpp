#include "hardware_mock.h"
#include "semaforo/semaforo_controlador.h"
#include "semaforo/semaforo_logica.h"
#ifdef ARDUINO
#include <Arduino.h>
#endif
#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

void test_controlador_inicia_en_rojo(void) {
  HardwareMock mock;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica, 50);

  controlador.iniciar();

  TEST_ASSERT_TRUE(mock.ledRojo);
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_FALSE(mock.ledVerde);
  TEST_ASSERT_EQUAL_STRING("ROJO (Detenerse)", mock.ultimoEstado);
  TEST_ASSERT_EQUAL(1, mock.vecesLedsActualizados);
  TEST_ASSERT_EQUAL(1, mock.vecesImpreso);
}

void test_controlador_ignora_ruido_sin_reaplicar_salidas(void) {
  HardwareMock mock;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica, 50);

  controlador.iniciar();

  // Simular rebote corto (< 50ms)
  mock.lecturaBoton = 1;
  mock.tiempoMs = 0;
  controlador.tick();

  mock.lecturaBoton = 0;
  mock.tiempoMs = 10;
  controlador.tick();

  mock.lecturaBoton = 1;
  mock.tiempoMs = 40;
  controlador.tick();

  TEST_ASSERT_TRUE(mock.ledRojo);
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_FALSE(mock.ledVerde);
  // No debió volver a escribir LEDs ni imprimir tras iniciar()
  TEST_ASSERT_EQUAL(1, mock.vecesLedsActualizados);
  TEST_ASSERT_EQUAL(1, mock.vecesImpreso);
}

void test_controlador_ciclo_completo_con_mock(void) {
  HardwareMock mock;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica, 50);

  controlador.iniciar();

  auto pulsarYEstabilizar = [&](unsigned long tInicio) {
    mock.lecturaBoton = 0;
    mock.tiempoMs = tInicio;
    controlador.tick();

    mock.tiempoMs = tInicio + 55;
    controlador.tick();

    mock.lecturaBoton = 1;
    mock.tiempoMs = tInicio + 100;
    controlador.tick();

    mock.tiempoMs = tInicio + 160;
    controlador.tick();
  };

  // 1. ROJO -> AMARILLO
  pulsarYEstabilizar(10);
  TEST_ASSERT_FALSE(mock.ledRojo);
  TEST_ASSERT_TRUE(mock.ledAmarillo);
  TEST_ASSERT_FALSE(mock.ledVerde);
  TEST_ASSERT_EQUAL_STRING("AMARILLO (Precaucion)", mock.ultimoEstado);

  // 2. AMARILLO -> VERDE
  pulsarYEstabilizar(200);
  TEST_ASSERT_FALSE(mock.ledRojo);
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_TRUE(mock.ledVerde);
  TEST_ASSERT_EQUAL_STRING("VERDE (Avanzar)", mock.ultimoEstado);

  // 3. VERDE -> ROJO
  pulsarYEstabilizar(400);
  TEST_ASSERT_TRUE(mock.ledRojo);
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_FALSE(mock.ledVerde);
  TEST_ASSERT_EQUAL_STRING("ROJO (Detenerse)", mock.ultimoEstado);
}

int runControladorTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_controlador_inicia_en_rojo);
  RUN_TEST(test_controlador_ignora_ruido_sin_reaplicar_salidas);
  RUN_TEST(test_controlador_ciclo_completo_con_mock);
  return UNITY_END();
}

#ifdef ARDUINO
void setup() {
  delay(2000);
  runControladorTests();
}
void loop() {}
#else
int main(int argc, char **argv) { return runControladorTests(); }
#endif
