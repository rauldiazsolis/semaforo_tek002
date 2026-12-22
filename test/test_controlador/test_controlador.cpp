#include "canal_mock.h"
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

    // Esperar a que venza la ventana de doble click (300ms desde tInicio+55)
    mock.tiempoMs = tInicio + 360;
    controlador.tick();
  };

  // 1. ROJO -> AMARILLO
  pulsarYEstabilizar(10);
  TEST_ASSERT_FALSE(mock.ledRojo);
  TEST_ASSERT_TRUE(mock.ledAmarillo);
  TEST_ASSERT_FALSE(mock.ledVerde);
  TEST_ASSERT_EQUAL_STRING("AMARILLO (Precaucion)", mock.ultimoEstado);

  // 2. AMARILLO -> VERDE
  pulsarYEstabilizar(500);
  TEST_ASSERT_FALSE(mock.ledRojo);
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_TRUE(mock.ledVerde);
  TEST_ASSERT_EQUAL_STRING("VERDE (Avanzar)", mock.ultimoEstado);

  // 3. VERDE -> ROJO
  pulsarYEstabilizar(1000);
  TEST_ASSERT_TRUE(mock.ledRojo);
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_FALSE(mock.ledVerde);
  TEST_ASSERT_EQUAL_STRING("ROJO (Detenerse)", mock.ultimoEstado);
}

void test_controlador_doble_click_activa_modo_auto(void) {
  HardwareMock mock;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica, 50);

  controlador.iniciar();

  // Primer click en t=65
  mock.lecturaBoton = 1;
  mock.tiempoMs = 0;
  controlador.tick();

  mock.lecturaBoton = 0;
  mock.tiempoMs = 10;
  controlador.tick();
  mock.tiempoMs = 65;
  controlador.tick();

  // Soltar y estabilizar
  mock.lecturaBoton = 1;
  mock.tiempoMs = 100;
  controlador.tick();
  mock.tiempoMs = 160;
  controlador.tick();

  // Segundo click en t=255 -> activa AUTO:1 (aún en ROJO)
  mock.lecturaBoton = 0;
  mock.tiempoMs = 200;
  controlador.tick();
  mock.tiempoMs = 255;
  controlador.tick();

  mock.lecturaBoton = 1;
  mock.tiempoMs = 300;
  controlador.tick();

  TEST_ASSERT_TRUE(logica.esModoAuto());
  TEST_ASSERT_TRUE(mock.ledRojo);

  // Al cumplirse los 1500ms de ROJO (t=1755), cambia solo a AMARILLO
  mock.tiempoMs = 1755;
  controlador.tick();

  TEST_ASSERT_FALSE(mock.ledRojo);
  TEST_ASSERT_TRUE(mock.ledAmarillo);
  TEST_ASSERT_FALSE(mock.ledVerde);
}

void test_controlador_ejecuta_comando_externo_set_y_notifica(void) {
  HardwareMock mock;
  CanalComandosMock canal;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica, 50, &canal);

  controlador.iniciar();
  TEST_ASSERT_EQUAL(1, canal.vecesNotificado);
  TEST_ASSERT_EQUAL(ROJO, canal.ultimoEstadoNotificado);
  TEST_ASSERT_FALSE(canal.ultimoModoAutoNotificado);

  canal.encolarComando("SET:VERDE");
  mock.tiempoMs = 100;
  controlador.tick();

  TEST_ASSERT_FALSE(mock.ledRojo);
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_TRUE(mock.ledVerde);
  TEST_ASSERT_EQUAL(2, canal.vecesNotificado);
  TEST_ASSERT_EQUAL(VERDE, canal.ultimoEstadoNotificado);
}

void test_controlador_comando_auto_notifica_cambio_de_modo(void) {
  HardwareMock mock;
  CanalComandosMock canal;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica, 50, &canal);

  controlador.iniciar();

  // AUTO:1 cambia el modo sin cambiar el color todavía -> debe notificar al canal
  canal.encolarComando("AUTO:1");
  mock.tiempoMs = 100;
  controlador.tick();

  TEST_ASSERT_TRUE(logica.esModoAuto());
  TEST_ASSERT_EQUAL(2, canal.vecesNotificado);
  TEST_ASSERT_EQUAL(ROJO, canal.ultimoEstadoNotificado);
  TEST_ASSERT_TRUE(canal.ultimoModoAutoNotificado);
  // No debió reescribir LEDs ni Serial porque el color no cambió
  TEST_ASSERT_EQUAL(1, mock.vecesLedsActualizados);

  // Al cumplirse 1500ms cambia a AMARILLO y notifica nuevamente
  mock.tiempoMs = 1600;
  controlador.tick();
  TEST_ASSERT_TRUE(mock.ledAmarillo);
  TEST_ASSERT_EQUAL(3, canal.vecesNotificado);
  TEST_ASSERT_EQUAL(AMARILLO, canal.ultimoEstadoNotificado);
}

void test_controlador_ignora_comando_externo_invalido(void) {
  HardwareMock mock;
  CanalComandosMock canal;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica, 50, &canal);

  controlador.iniciar();

  canal.encolarComando("COMANDO_INVALIDO");
  mock.tiempoMs = 100;
  controlador.tick();

  TEST_ASSERT_TRUE(mock.ledRojo);
  TEST_ASSERT_EQUAL(1, canal.vecesNotificado);
  TEST_ASSERT_EQUAL(1, mock.vecesLedsActualizados);
}

int runControladorTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_controlador_inicia_en_rojo);
  RUN_TEST(test_controlador_ignora_ruido_sin_reaplicar_salidas);
  RUN_TEST(test_controlador_ciclo_completo_con_mock);
  RUN_TEST(test_controlador_doble_click_activa_modo_auto);
  RUN_TEST(test_controlador_ejecuta_comando_externo_set_y_notifica);
  RUN_TEST(test_controlador_comando_auto_notifica_cambio_de_modo);
  RUN_TEST(test_controlador_ignora_comando_externo_invalido);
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
