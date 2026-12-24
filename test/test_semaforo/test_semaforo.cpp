#include "semaforo/semaforo_logica.h"
#ifdef ARDUINO
#include <Arduino.h>
#endif
#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

void test_estado_inicial_es_rojo_y_manual(void) {
  SemaforoLogica semaforo;
  TEST_ASSERT_TRUE(semaforo.obtenerEstado() == EstadoSemaforo::ROJO);
  TEST_ASSERT_EQUAL_STRING("ROJO", semaforo.obtenerNombreEstado());
  TEST_ASSERT_FALSE(semaforo.esModoAuto());
}

void test_comando_next_y_set_fijan_estado_y_desactivan_auto(void) {
  SemaforoLogica semaforo;

  semaforo.ejecutarComando(parsearComando("AUTO:1"), 100);
  TEST_ASSERT_TRUE(semaforo.esModoAuto());

  // NEXT avanza ROJO -> AMARILLO y pasa a manual
  TEST_ASSERT_TRUE(semaforo.ejecutarComando(parsearComando("NEXT"), 200));
  TEST_ASSERT_TRUE(semaforo.obtenerEstado() == EstadoSemaforo::AMARILLO);
  TEST_ASSERT_FALSE(semaforo.esModoAuto());

  // SET:AMARILLO sobre el mismo estado no reporta cambio
  TEST_ASSERT_FALSE(
      semaforo.ejecutarComando(parsearComando("SET:AMARILLO"), 300));

  // SET:VERDE cambia estado y desactiva modo auto
  semaforo.ejecutarComando(parsearComando("AUTO:1"), 400);
  TEST_ASSERT_TRUE(semaforo.ejecutarComando(parsearComando("SET:VERDE"), 500));
  TEST_ASSERT_TRUE(semaforo.obtenerEstado() == EstadoSemaforo::VERDE);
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
  TEST_ASSERT_TRUE(semaforo.obtenerEstado() == EstadoSemaforo::ROJO);

  // En t=1500ms (500ms transcurridos) pasa a AMARILLO
  TEST_ASSERT_TRUE(semaforo.actualizar(1500));
  TEST_ASSERT_TRUE(semaforo.obtenerEstado() == EstadoSemaforo::AMARILLO);

  // En t=1700ms (+200ms) pasa a VERDE
  TEST_ASSERT_TRUE(semaforo.actualizar(1700));
  TEST_ASSERT_TRUE(semaforo.obtenerEstado() == EstadoSemaforo::VERDE);

  // En t=2100ms (+400ms) vuelve a ROJO
  TEST_ASSERT_TRUE(semaforo.actualizar(2100));
  TEST_ASSERT_TRUE(semaforo.obtenerEstado() == EstadoSemaforo::ROJO);
}

void test_aplica_y_exporta_configuracion_sin_pisar_wifi(void) {
  SemaforoLogica semaforo;
  ConfigSemaforo cfg;
  cfg.establecerWifi("MiRed", "Clave");
  cfg.estado = EstadoSemaforo::VERDE;
  cfg.modoAuto = true;
  cfg.tiempoRojoMs = 2000;
  cfg.tiempoAmarilloMs = 800;
  cfg.tiempoVerdeMs = 2500;

  semaforo.aplicarConfiguracion(cfg);
  TEST_ASSERT_TRUE(semaforo.obtenerEstado() == EstadoSemaforo::VERDE);
  TEST_ASSERT_TRUE(semaforo.esModoAuto());
  TEST_ASSERT_EQUAL_UINT32(2500, semaforo.obtenerTiempoEstadoMs(EstadoSemaforo::VERDE));

  semaforo.ejecutarComando(parsearComando("SET:AMARILLO"), 100);
  semaforo.exportarConfiguracion(cfg);

  TEST_ASSERT_TRUE(cfg.estado == EstadoSemaforo::AMARILLO);
  TEST_ASSERT_FALSE(cfg.modoAuto);
  TEST_ASSERT_EQUAL_STRING("MiRed", cfg.ssid);
  TEST_ASSERT_EQUAL_STRING("Clave", cfg.password);
}

void test_modo_nocturno_destella_y_next_vuelve_a_rojo(void) {
  SemaforoLogica semaforo;

  semaforo.ejecutarComando(parsearComando("AUTO:1"), 100);
  TEST_ASSERT_TRUE(semaforo.ejecutarComando(parsearComando("SET:NOCTURNO"), 200));
  TEST_ASSERT_TRUE(semaforo.obtenerEstado() == EstadoSemaforo::NOCTURNO);
  TEST_ASSERT_EQUAL_STRING("NOCTURNO", semaforo.obtenerNombreEstado());
  TEST_ASSERT_FALSE(semaforo.esModoAuto());
  TEST_ASSERT_TRUE(semaforo.amarilloEncendido());

  // No avanza estado lógico en actualizar()
  TEST_ASSERT_FALSE(semaforo.actualizar(700));

  // Antes de 500ms no alterna destello
  TEST_ASSERT_FALSE(semaforo.actualizarDestello(699));
  TEST_ASSERT_TRUE(semaforo.amarilloEncendido());

  // En +500ms apaga amarillo; en +1000ms vuelve a encender
  TEST_ASSERT_TRUE(semaforo.actualizarDestello(700));
  TEST_ASSERT_FALSE(semaforo.amarilloEncendido());
  TEST_ASSERT_TRUE(semaforo.actualizarDestello(1200));
  TEST_ASSERT_TRUE(semaforo.amarilloEncendido());

  // NEXT sale de NOCTURNO hacia ROJO
  TEST_ASSERT_TRUE(semaforo.ejecutarComando(parsearComando("NEXT"), 1300));
  TEST_ASSERT_TRUE(semaforo.obtenerEstado() == EstadoSemaforo::ROJO);
  TEST_ASSERT_FALSE(semaforo.amarilloEncendido());
}

void test_comando_brillo_actualiza_porcentaje_sin_cambiar_estado(void) {
  SemaforoLogica semaforo;
  TEST_ASSERT_EQUAL_UINT8(100, semaforo.obtenerBrilloPct());

  semaforo.ejecutarComando(parsearComando("SET:VERDE"), 100);
  semaforo.ejecutarComando(parsearComando("AUTO:1"), 100);

  TEST_ASSERT_FALSE(semaforo.ejecutarComando(parsearComando("BRILLO:25"), 150));
  TEST_ASSERT_EQUAL_UINT8(25, semaforo.obtenerBrilloPct());
  TEST_ASSERT_TRUE(semaforo.obtenerEstado() == EstadoSemaforo::VERDE);
  TEST_ASSERT_TRUE(semaforo.esModoAuto());
}

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_estado_inicial_es_rojo_y_manual);
  RUN_TEST(test_comando_next_y_set_fijan_estado_y_desactivan_auto);
  RUN_TEST(test_modo_auto_avanza_segun_tiempos_configurados);
  RUN_TEST(test_aplica_y_exporta_configuracion_sin_pisar_wifi);
  RUN_TEST(test_modo_nocturno_destella_y_next_vuelve_a_rojo);
  RUN_TEST(test_comando_brillo_actualiza_porcentaje_sin_cambiar_estado);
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
