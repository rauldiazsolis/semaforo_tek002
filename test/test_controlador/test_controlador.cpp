#include "almacen_mock.h"
#include "canal_mock.h"
#include "hardware_mock.h"
#include "semaforo/canal_multiplexor.h"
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

    // Esperar a que venza la ventana de doble click (300ms desde tInicio+160)
    mock.tiempoMs = tInicio + 500;
    controlador.tick();
  };

  // 1. ROJO -> AMARILLO
  pulsarYEstabilizar(10);
  TEST_ASSERT_FALSE(mock.ledRojo);
  TEST_ASSERT_TRUE(mock.ledAmarillo);
  TEST_ASSERT_FALSE(mock.ledVerde);
  TEST_ASSERT_EQUAL_STRING("AMARILLO (Precaucion)", mock.ultimoEstado);

  // 2. AMARILLO -> VERDE
  pulsarYEstabilizar(600);
  TEST_ASSERT_FALSE(mock.ledRojo);
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_TRUE(mock.ledVerde);
  TEST_ASSERT_EQUAL_STRING("VERDE (Avanzar)", mock.ultimoEstado);

  // 3. VERDE -> ROJO
  pulsarYEstabilizar(1200);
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

  // Primer click corto: presiona t=10..65, suelta t=100..155
  mock.lecturaBoton = 1;
  mock.tiempoMs = 0;
  controlador.tick();

  mock.lecturaBoton = 0;
  mock.tiempoMs = 10;
  controlador.tick();
  mock.tiempoMs = 65;
  controlador.tick();

  mock.lecturaBoton = 1;
  mock.tiempoMs = 100;
  controlador.tick();
  mock.tiempoMs = 155;
  controlador.tick();

  // Segundo click corto: presiona t=180..235, suelta t=260..315 (< 155+220) -> AUTO:1
  mock.lecturaBoton = 0;
  mock.tiempoMs = 180;
  controlador.tick();
  mock.tiempoMs = 235;
  controlador.tick();

  mock.lecturaBoton = 1;
  mock.tiempoMs = 260;
  controlador.tick();
  mock.tiempoMs = 315;
  controlador.tick();

  TEST_ASSERT_TRUE(logica.esModoAuto());
  TEST_ASSERT_TRUE(mock.ledRojo);

  // Al cumplirse los 1500ms de ROJO (t=315+1500 = 1815), cambia solo a AMARILLO
  mock.tiempoMs = 1815;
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

void test_controlador_restaura_config_al_iniciar(void) {
  HardwareMock mock;
  CanalComandosMock canal;
  AlmacenMock almacen;
  almacen.tieneDatosPrevios = true;
  almacen.guardado.estado = VERDE;
  almacen.guardado.tiempoVerdeMs = 2200;

  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica, 50, &canal, &almacen);

  controlador.iniciar();

  TEST_ASSERT_EQUAL(1, almacen.vecesCargado);
  TEST_ASSERT_FALSE(mock.ledRojo);
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_TRUE(mock.ledVerde);
  TEST_ASSERT_EQUAL(VERDE, canal.ultimoEstadoNotificado);
  TEST_ASSERT_EQUAL_UINT32(2200, logica.obtenerTiempoEstadoMs(VERDE));
}

void test_controlador_guarda_solo_acciones_explicitas_no_ticks_auto(void) {
  HardwareMock mock;
  CanalComandosMock canal;
  AlmacenMock almacen;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica, 50, &canal, &almacen);

  controlador.iniciar();
  TEST_ASSERT_EQUAL(0, almacen.vecesGuardado);

  // Configurar tiempos y activar AUTO:1 -> 2 acciones explícitas -> 2 guardados
  canal.encolarComando("TIEMPOS:500,200,500");
  mock.tiempoMs = 100;
  controlador.tick();

  canal.encolarComando("AUTO:1");
  mock.tiempoMs = 200;
  controlador.tick();
  TEST_ASSERT_EQUAL(2, almacen.vecesGuardado);
  TEST_ASSERT_TRUE(almacen.guardado.modoAuto);

  // Avance automático por tiempo (t=700 -> AMARILLO) NO debe escribir en Flash
  mock.tiempoMs = 700;
  controlador.tick();
  TEST_ASSERT_TRUE(mock.ledAmarillo);
  TEST_ASSERT_EQUAL(2, almacen.vecesGuardado);
}

void test_multiplexor_lee_y_notifica_multiples_canales(void) {
  HardwareMock mock;
  CanalComandosMock canalBle;
  CanalComandosMock canalWeb;
  CanalMultiplexor mux;
  TEST_ASSERT_TRUE(mux.agregar(&canalBle));
  TEST_ASSERT_TRUE(mux.agregar(&canalWeb));
  TEST_ASSERT_FALSE(mux.agregar(nullptr));

  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica, 50, &mux);

  controlador.iniciar();
  TEST_ASSERT_EQUAL(1, canalBle.vecesNotificado);
  TEST_ASSERT_EQUAL(1, canalWeb.vecesNotificado);

  // Ambos canales encolan comando: primero atiende canalBle, luego canalWeb
  canalBle.encolarComando("SET:VERDE");
  canalWeb.encolarComando("SET:AMARILLO");

  mock.tiempoMs = 100;
  controlador.tick();
  TEST_ASSERT_TRUE(mock.ledVerde);
  TEST_ASSERT_EQUAL(VERDE, canalBle.ultimoEstadoNotificado);
  TEST_ASSERT_EQUAL(VERDE, canalWeb.ultimoEstadoNotificado);

  mock.tiempoMs = 200;
  controlador.tick();
  TEST_ASSERT_TRUE(mock.ledAmarillo);
  TEST_ASSERT_EQUAL(AMARILLO, canalBle.ultimoEstadoNotificado);
  TEST_ASSERT_EQUAL(AMARILLO, canalWeb.ultimoEstadoNotificado);
}

void test_controlador_long_click_se_consume_sin_cambiar_semaforo(void) {
  HardwareMock mock;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica, 50);

  controlador.iniciar();
  TEST_ASSERT_FALSE(controlador.consumirLongClick());

  mock.lecturaBoton = 1;
  mock.tiempoMs = 0;
  controlador.tick();

  mock.lecturaBoton = 0;
  mock.tiempoMs = 10;
  controlador.tick();
  mock.tiempoMs = 65;
  controlador.tick();

  mock.tiempoMs = 3065;
  controlador.tick();

  TEST_ASSERT_TRUE(controlador.consumirLongClick());
  TEST_ASSERT_FALSE(controlador.consumirLongClick());
  TEST_ASSERT_TRUE(mock.ledRojo);
  TEST_ASSERT_EQUAL(1, mock.vecesLedsActualizados);
}

void test_controlador_click_en_auto_solo_detiene_sin_avanzar(void) {
  HardwareMock mock;
  CanalComandosMock canal;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica, 25, &canal);

  controlador.iniciar();
  canal.encolarComando("AUTO:1");
  mock.tiempoMs = 50;
  controlador.tick();
  TEST_ASSERT_TRUE(logica.esModoAuto());
  TEST_ASSERT_TRUE(mock.ledRojo);

  // Click simple mientras está en AUTO -> pasa a manual y se queda en ROJO
  mock.lecturaBoton = 1;
  mock.tiempoMs = 100;
  controlador.tick();
  mock.lecturaBoton = 0;
  mock.tiempoMs = 110;
  controlador.tick();
  mock.tiempoMs = 140;
  controlador.tick();
  mock.lecturaBoton = 1;
  mock.tiempoMs = 160;
  controlador.tick();
  mock.tiempoMs = 190;
  controlador.tick();
  mock.tiempoMs = 500;
  controlador.tick();

  TEST_ASSERT_FALSE(logica.esModoAuto());
  TEST_ASSERT_TRUE(mock.ledRojo);
  TEST_ASSERT_FALSE(canal.ultimoModoAutoNotificado);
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
  RUN_TEST(test_controlador_restaura_config_al_iniciar);
  RUN_TEST(test_controlador_guarda_solo_acciones_explicitas_no_ticks_auto);
  RUN_TEST(test_multiplexor_lee_y_notifica_multiples_canales);
  RUN_TEST(test_controlador_long_click_se_consume_sin_cambiar_semaforo);
  RUN_TEST(test_controlador_click_en_auto_solo_detiene_sin_avanzar);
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
