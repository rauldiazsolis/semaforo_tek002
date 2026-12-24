#include "almacen_mock.h"
#include "app/app_coordinador.h"
#include "canal_mock.h"
#include "entrada/canal_boton.h"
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
  SemaforoControlador controlador(mock, logica);

  controlador.iniciar();

  TEST_ASSERT_TRUE(mock.ledRojo);
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_FALSE(mock.ledVerde);
  TEST_ASSERT_EQUAL_STRING("ROJO", mock.ultimoEstado);
  TEST_ASSERT_EQUAL(1, mock.vecesLedsActualizados);
  TEST_ASSERT_EQUAL(1, mock.vecesImpreso);
}

void test_controlador_ignora_ruido_sin_reaplicar_salidas(void) {
  HardwareMock mock;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica);
  CanalBoton canalBoton(mock, 50, 300, 3000);
  AppCoordinador app(controlador, &canalBoton);

  app.iniciar();

  // Simular rebote corto (< 50ms)
  mock.lecturaBoton = 1;
  mock.tiempoMs = 0;
  app.tick();

  mock.lecturaBoton = 0;
  mock.tiempoMs = 10;
  app.tick();

  mock.lecturaBoton = 1;
  mock.tiempoMs = 40;
  app.tick();

  TEST_ASSERT_TRUE(mock.ledRojo);
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_FALSE(mock.ledVerde);
  TEST_ASSERT_EQUAL(1, mock.vecesLedsActualizados);
  TEST_ASSERT_EQUAL(1, mock.vecesImpreso);
}

void test_controlador_ciclo_completo_con_mock(void) {
  HardwareMock mock;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica);
  CanalBoton canalBoton(mock, 50, 300, 3000);
  AppCoordinador app(controlador, &canalBoton);

  app.iniciar();

  auto pulsarYEstabilizar = [&](unsigned long tInicio) {
    mock.lecturaBoton = 0;
    mock.tiempoMs = tInicio;
    app.tick();

    mock.tiempoMs = tInicio + 55;
    app.tick();

    mock.lecturaBoton = 1;
    mock.tiempoMs = tInicio + 100;
    app.tick();

    mock.tiempoMs = tInicio + 160;
    app.tick();

    mock.tiempoMs = tInicio + 500;
    app.tick();
  };

  pulsarYEstabilizar(10);
  TEST_ASSERT_FALSE(mock.ledRojo);
  TEST_ASSERT_TRUE(mock.ledAmarillo);
  TEST_ASSERT_FALSE(mock.ledVerde);
  TEST_ASSERT_EQUAL_STRING("AMARILLO", mock.ultimoEstado);

  pulsarYEstabilizar(600);
  TEST_ASSERT_FALSE(mock.ledRojo);
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_TRUE(mock.ledVerde);
  TEST_ASSERT_EQUAL_STRING("VERDE", mock.ultimoEstado);

  pulsarYEstabilizar(1200);
  TEST_ASSERT_TRUE(mock.ledRojo);
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_FALSE(mock.ledVerde);
  TEST_ASSERT_EQUAL_STRING("ROJO", mock.ultimoEstado);
}

void test_controlador_doble_click_activa_modo_auto(void) {
  HardwareMock mock;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica);
  CanalBoton canalBoton(mock, 50, 220, 3000);
  AppCoordinador app(controlador, &canalBoton);

  app.iniciar();

  // Primer click corto: presiona t=10..65, suelta t=100..155
  mock.lecturaBoton = 1;
  mock.tiempoMs = 0;
  app.tick();

  mock.lecturaBoton = 0;
  mock.tiempoMs = 10;
  app.tick();
  mock.tiempoMs = 65;
  app.tick();

  mock.lecturaBoton = 1;
  mock.tiempoMs = 100;
  app.tick();
  mock.tiempoMs = 155;
  app.tick();

  // Segundo click corto: presiona t=180..235, suelta t=260..315 -> AUTO:1
  mock.lecturaBoton = 0;
  mock.tiempoMs = 180;
  app.tick();
  mock.tiempoMs = 235;
  app.tick();

  mock.lecturaBoton = 1;
  mock.tiempoMs = 260;
  app.tick();
  mock.tiempoMs = 315;
  app.tick();

  TEST_ASSERT_TRUE(logica.esModoAuto());
  TEST_ASSERT_TRUE(mock.ledRojo);

  // Al cumplirse los 1500ms de ROJO (t=315+1500 = 1815), cambia solo a AMARILLO
  mock.tiempoMs = 1815;
  app.tick();

  TEST_ASSERT_FALSE(mock.ledRojo);
  TEST_ASSERT_TRUE(mock.ledAmarillo);
  TEST_ASSERT_FALSE(mock.ledVerde);
}

void test_controlador_ejecuta_comando_externo_set_y_notifica(void) {
  HardwareMock mock;
  CanalComandosMock canal;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica);
  AppCoordinador app(controlador, &canal);

  app.iniciar();
  TEST_ASSERT_EQUAL(1, canal.vecesNotificado);
  TEST_ASSERT_TRUE(canal.ultimoEstadoNotificado == EstadoSemaforo::ROJO);
  TEST_ASSERT_FALSE(canal.ultimoModoAutoNotificado);

  canal.encolarComando("SET:VERDE");
  mock.tiempoMs = 100;
  app.tick();

  TEST_ASSERT_FALSE(mock.ledRojo);
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_TRUE(mock.ledVerde);
  TEST_ASSERT_EQUAL(2, canal.vecesNotificado);
  TEST_ASSERT_TRUE(canal.ultimoEstadoNotificado == EstadoSemaforo::VERDE);
}

void test_controlador_comando_auto_notifica_cambio_de_modo(void) {
  HardwareMock mock;
  CanalComandosMock canal;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica);
  AppCoordinador app(controlador, &canal);

  app.iniciar();

  canal.encolarComando("AUTO:1");
  mock.tiempoMs = 100;
  app.tick();

  TEST_ASSERT_TRUE(logica.esModoAuto());
  TEST_ASSERT_EQUAL(2, canal.vecesNotificado);
  TEST_ASSERT_TRUE(canal.ultimoEstadoNotificado == EstadoSemaforo::ROJO);
  TEST_ASSERT_TRUE(canal.ultimoModoAutoNotificado);
  TEST_ASSERT_EQUAL(1, mock.vecesLedsActualizados);

  mock.tiempoMs = 1600;
  app.tick();
  TEST_ASSERT_TRUE(mock.ledAmarillo);
  TEST_ASSERT_EQUAL(3, canal.vecesNotificado);
  TEST_ASSERT_TRUE(canal.ultimoEstadoNotificado == EstadoSemaforo::AMARILLO);
}

void test_controlador_ignora_comando_externo_invalido(void) {
  HardwareMock mock;
  CanalComandosMock canal;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica);
  AppCoordinador app(controlador, &canal);

  app.iniciar();

  canal.encolarComando("COMANDO_INVALIDO");
  mock.tiempoMs = 100;
  app.tick();

  TEST_ASSERT_TRUE(mock.ledRojo);
  TEST_ASSERT_EQUAL(1, canal.vecesNotificado);
  TEST_ASSERT_EQUAL(1, mock.vecesLedsActualizados);
}

void test_controlador_restaura_config_al_iniciar(void) {
  HardwareMock mock;
  CanalComandosMock canal;
  AlmacenMock almacen;
  almacen.tieneDatosPrevios = true;
  almacen.guardado.estado = EstadoSemaforo::VERDE;
  almacen.guardado.tiempoVerdeMs = 2200;

  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica);
  AppCoordinador app(controlador, &canal, &almacen);

  app.iniciar();

  TEST_ASSERT_EQUAL(1, almacen.vecesCargado);
  TEST_ASSERT_FALSE(mock.ledRojo);
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_TRUE(mock.ledVerde);
  TEST_ASSERT_TRUE(canal.ultimoEstadoNotificado == EstadoSemaforo::VERDE);
  TEST_ASSERT_EQUAL_UINT32(2200, logica.obtenerTiempoEstadoMs(EstadoSemaforo::VERDE));
}

void test_controlador_guarda_solo_acciones_explicitas_no_ticks_auto(void) {
  HardwareMock mock;
  CanalComandosMock canal;
  AlmacenMock almacen;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica);
  AppCoordinador app(controlador, &canal, &almacen);

  app.iniciar();
  TEST_ASSERT_EQUAL(0, almacen.vecesGuardado);

  canal.encolarComando("TIEMPOS:500,200,500");
  mock.tiempoMs = 100;
  app.tick();

  canal.encolarComando("AUTO:1");
  mock.tiempoMs = 200;
  app.tick();
  TEST_ASSERT_EQUAL(2, almacen.vecesGuardado);
  TEST_ASSERT_TRUE(almacen.guardado.modoAuto);

  mock.tiempoMs = 700;
  app.tick();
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
  SemaforoControlador controlador(mock, logica);
  AppCoordinador app(controlador, &mux);

  app.iniciar();
  TEST_ASSERT_EQUAL(1, canalBle.vecesNotificado);
  TEST_ASSERT_EQUAL(1, canalWeb.vecesNotificado);

  canalBle.encolarComando("SET:VERDE");
  canalWeb.encolarComando("SET:AMARILLO");

  mock.tiempoMs = 100;
  app.tick();
  TEST_ASSERT_TRUE(mock.ledVerde);
  TEST_ASSERT_TRUE(canalBle.ultimoEstadoNotificado == EstadoSemaforo::VERDE);
  TEST_ASSERT_TRUE(canalWeb.ultimoEstadoNotificado == EstadoSemaforo::VERDE);

  mock.tiempoMs = 200;
  app.tick();
  TEST_ASSERT_TRUE(mock.ledAmarillo);
  TEST_ASSERT_TRUE(canalBle.ultimoEstadoNotificado == EstadoSemaforo::AMARILLO);
  TEST_ASSERT_TRUE(canalWeb.ultimoEstadoNotificado == EstadoSemaforo::AMARILLO);
}

void test_controlador_long_click_se_consume_sin_cambiar_semaforo(void) {
  HardwareMock mock;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica);
  CanalBoton canalBoton(mock, 50, 300, 3000);
  AppCoordinador app(controlador, &canalBoton);

  app.iniciar();
  TEST_ASSERT_FALSE(canalBoton.consumirLongClick());

  mock.lecturaBoton = 1;
  mock.tiempoMs = 0;
  app.tick();

  mock.lecturaBoton = 0;
  mock.tiempoMs = 10;
  app.tick();
  mock.tiempoMs = 65;
  app.tick();

  mock.tiempoMs = 3065;
  app.tick();

  TEST_ASSERT_TRUE(canalBoton.consumirLongClick());
  TEST_ASSERT_FALSE(canalBoton.consumirLongClick());
  TEST_ASSERT_TRUE(mock.ledRojo);
  TEST_ASSERT_EQUAL(1, mock.vecesLedsActualizados);
}

void test_controlador_click_en_auto_solo_detiene_sin_avanzar(void) {
  HardwareMock mock;
  CanalComandosMock canalExt;
  CanalBoton canalBoton(mock, 25, 300, 3000);
  CanalMultiplexor mux;
  mux.agregar(&canalBoton);
  mux.agregar(&canalExt);

  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica);
  AppCoordinador app(controlador, &mux);

  app.iniciar();
  canalExt.encolarComando("AUTO:1");
  mock.tiempoMs = 50;
  app.tick();
  TEST_ASSERT_TRUE(logica.esModoAuto());
  TEST_ASSERT_TRUE(mock.ledRojo);

  // Click simple mientras está en AUTO -> CanalBoton emite AUTO:0 y queda en ROJO
  mock.lecturaBoton = 1;
  mock.tiempoMs = 100;
  app.tick();
  mock.lecturaBoton = 0;
  mock.tiempoMs = 110;
  app.tick();
  mock.tiempoMs = 140;
  app.tick();
  mock.lecturaBoton = 1;
  mock.tiempoMs = 160;
  app.tick();
  mock.tiempoMs = 190;
  app.tick();
  mock.tiempoMs = 500;
  app.tick();

  TEST_ASSERT_FALSE(logica.esModoAuto());
  TEST_ASSERT_TRUE(mock.ledRojo);
  TEST_ASSERT_FALSE(canalExt.ultimoModoAutoNotificado);
}

void test_comando_invalido_notifica_error_sin_cambiar_estado(void) {
  HardwareMock mock;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica);
  CanalComandosMock canal;
  AlmacenMock almacen;
  AppCoordinador app(controlador, &canal, &almacen);

  app.iniciar();
  int guardadosAntes = almacen.vecesGuardado;
  canal.encolarComando("FOO");
  app.tick();

  TEST_ASSERT_TRUE(mock.ledRojo);
  TEST_ASSERT_EQUAL_INT(guardadosAntes, almacen.vecesGuardado);
  TEST_ASSERT_EQUAL_INT(1, canal.vecesMensajeNotificado);
  TEST_ASSERT_EQUAL_STRING(TEXTO_ERROR_COMANDO, canal.ultimoMensaje);
}

void test_comando_help_notifica_ayuda_solo_al_canal_origen(void) {
  HardwareMock mock;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica);
  CanalComandosMock canalSerial;
  CanalComandosMock canalBle;
  CanalMultiplexor mux;
  mux.agregar(&canalSerial);
  mux.agregar(&canalBle);
  AlmacenMock almacen;
  AppCoordinador app(controlador, &mux, &almacen);

  app.iniciar();
  int guardadosAntes = almacen.vecesGuardado;

  canalBle.encolarComando("HELP");
  app.tick();

  TEST_ASSERT_TRUE(mock.ledRojo);
  TEST_ASSERT_EQUAL_INT(guardadosAntes, almacen.vecesGuardado);
  TEST_ASSERT_EQUAL_INT(0, canalSerial.vecesMensajeNotificado);
  TEST_ASSERT_EQUAL_INT(1, canalBle.vecesMensajeNotificado);
  TEST_ASSERT_EQUAL_STRING(TEXTO_AYUDA_COMANDOS, canalBle.ultimoMensaje);
}

void test_modo_nocturno_parpadea_sin_notificar_estado_repetido(void) {
  HardwareMock mock;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica);
  CanalComandosMock canal;
  AlmacenMock almacen;
  AppCoordinador app(controlador, &canal, &almacen);

  app.iniciar();
  mock.tiempoMs = 100;
  canal.encolarComando("SET:NOCTURNO");
  app.tick();

  TEST_ASSERT_FALSE(mock.ledRojo);
  TEST_ASSERT_TRUE(mock.ledAmarillo);
  TEST_ASSERT_FALSE(mock.ledVerde);
  int notificacionesAlEntrar = canal.vecesNotificado;
  int guardadosAlEntrar = almacen.vecesGuardado;

  // A los 500ms apaga el LED amarillo sin notificar ni guardar en NVS
  mock.tiempoMs = 600;
  app.tick();
  TEST_ASSERT_FALSE(mock.ledAmarillo);
  TEST_ASSERT_EQUAL_INT(notificacionesAlEntrar, canal.vecesNotificado);
  TEST_ASSERT_EQUAL_INT(guardadosAlEntrar, almacen.vecesGuardado);

  // A los 1000ms vuelve a encender el LED amarillo sin notificar ni guardar
  mock.tiempoMs = 1100;
  app.tick();
  TEST_ASSERT_TRUE(mock.ledAmarillo);
  TEST_ASSERT_EQUAL_INT(notificacionesAlEntrar, canal.vecesNotificado);
  TEST_ASSERT_EQUAL_INT(guardadosAlEntrar, almacen.vecesGuardado);
}

void test_comando_brillo_actualiza_pwm_y_reaplica_leds(void) {
  HardwareMock mock;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica);

  controlador.iniciar();
  int ledsAntes = mock.vecesLedsActualizados;
  int impresoAntes = mock.vecesImpreso;

  TEST_ASSERT_FALSE(controlador.ejecutarComando(parsearComando("BRILLO:40")));
  TEST_ASSERT_EQUAL_UINT8(40, mock.ultimoBrilloPct);
  TEST_ASSERT_EQUAL_INT(1, mock.vecesBrilloActualizado);
  TEST_ASSERT_EQUAL_INT(ledsAntes + 1, mock.vecesLedsActualizados);
  TEST_ASSERT_EQUAL_INT(impresoAntes, mock.vecesImpreso);
}

void test_app_guardar_config_no_pisa_wifi_ni_mqtt_externos(void) {
  HardwareMock mock;
  SemaforoLogica logica;
  SemaforoControlador controlador(mock, logica);
  CanalComandosMock canal;
  AlmacenMock almacen;
  AppCoordinador app(controlador, &canal, &almacen);

  app.iniciar();

  // Simula otro modulo (SistemaRedESP32) guardando WiFi y MQTT en NVS
  ConfigSemaforo externa;
  almacen.cargar(externa);
  externa.establecerWifi("MiRed", "ClaveWifi");
  externa.establecerMqtt("mqtt.contax.ar", 8883, "semaforo1", "ClaveMqtt");
  almacen.guardar(externa);

  // Una accion del semaforo no debe pisar WiFi ni MQTT con la copia vieja
  canal.encolarComando("SET:VERDE");
  app.tick();

  ConfigSemaforo resultante;
  almacen.cargar(resultante);
  TEST_ASSERT_TRUE(resultante.estado == EstadoSemaforo::VERDE);
  TEST_ASSERT_EQUAL_STRING("MiRed", resultante.ssid);
  TEST_ASSERT_EQUAL_STRING("ClaveWifi", resultante.password);
  TEST_ASSERT_EQUAL_STRING("mqtt.contax.ar", resultante.mqttHost);
  TEST_ASSERT_EQUAL_UINT16(8883, resultante.mqttPuerto);
  TEST_ASSERT_EQUAL_STRING("semaforo1", resultante.mqttUsuario);
  TEST_ASSERT_EQUAL_STRING("ClaveMqtt", resultante.mqttClave);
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
  RUN_TEST(test_comando_invalido_notifica_error_sin_cambiar_estado);
  RUN_TEST(test_comando_help_notifica_ayuda_solo_al_canal_origen);
  RUN_TEST(test_modo_nocturno_parpadea_sin_notificar_estado_repetido);
  RUN_TEST(test_comando_brillo_actualiza_pwm_y_reaplica_leds);
  RUN_TEST(test_app_guardar_config_no_pisa_wifi_ni_mqtt_externos);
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
