#include "semaforo/semaforo_comando.h"
#ifdef ARDUINO
#include <Arduino.h>
#endif
#include <unity.h>

void setUp(void) {}
void tearDown(void) {}

void test_parsea_comando_next(void) {
  ComandoSemaforo cmd = parsearComando("NEXT");
  TEST_ASSERT_EQUAL(TipoComando::SIGUIENTE, cmd.tipo);
}

void test_parsea_comando_set_estados_validos(void) {
  ComandoSemaforo r = parsearComando("SET:ROJO");
  TEST_ASSERT_EQUAL(TipoComando::FIJAR_ESTADO, r.tipo);
  TEST_ASSERT_TRUE(r.estado == EstadoSemaforo::ROJO);

  ComandoSemaforo a = parsearComando("SET:AMARILLO");
  TEST_ASSERT_EQUAL(TipoComando::FIJAR_ESTADO, a.tipo);
  TEST_ASSERT_TRUE(a.estado == EstadoSemaforo::AMARILLO);

  ComandoSemaforo v = parsearComando("SET:VERDE");
  TEST_ASSERT_EQUAL(TipoComando::FIJAR_ESTADO, v.tipo);
  TEST_ASSERT_TRUE(v.estado == EstadoSemaforo::VERDE);

  ComandoSemaforo n = parsearComando("SET:NOCTURNO");
  TEST_ASSERT_EQUAL(TipoComando::FIJAR_ESTADO, n.tipo);
  TEST_ASSERT_TRUE(n.estado == EstadoSemaforo::NOCTURNO);
}

void test_parsea_comando_auto(void) {
  ComandoSemaforo on = parsearComando("AUTO:1");
  TEST_ASSERT_EQUAL(TipoComando::MODO_AUTO, on.tipo);
  TEST_ASSERT_TRUE(on.modoAuto);

  ComandoSemaforo off = parsearComando("AUTO:0");
  TEST_ASSERT_EQUAL(TipoComando::MODO_AUTO, off.tipo);
  TEST_ASSERT_FALSE(off.modoAuto);
}

void test_parsea_comando_tiempos_validos(void) {
  ComandoSemaforo cmd = parsearComando("TIEMPOS:3000,1000,2500");
  TEST_ASSERT_EQUAL(TipoComando::CONFIGURAR_TIEMPOS, cmd.tipo);
  TEST_ASSERT_EQUAL_UINT32(3000, cmd.tiempoRojoMs);
  TEST_ASSERT_EQUAL_UINT32(1000, cmd.tiempoAmarilloMs);
  TEST_ASSERT_EQUAL_UINT32(2500, cmd.tiempoVerdeMs);
}

void test_rechaza_comandos_invalidos_o_no_estrictos(void) {
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando(nullptr).tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("next").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando(" NEXT ").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("NEXT\n").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("SET:verde").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("SET:AZUL").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("AUTO:ON").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("AUTO:2").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("TIEMPOS:100,200").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("TIEMPOS:0,200,300").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("TIEMPOS:100,abc,300").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("TIEMPOS:100,200,300,400").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("help").tipo);
}

void test_parsea_comando_help(void) {
  TEST_ASSERT_EQUAL(TipoComando::AYUDA, parsearComando("HELP").tipo);
  TEST_ASSERT_EQUAL(TipoComando::AYUDA, parsearComando("?").tipo);
}

void test_parsea_comando_brillo(void) {
  ComandoSemaforo cero = parsearComando("BRILLO:0");
  TEST_ASSERT_EQUAL(TipoComando::CONFIGURAR_BRILLO, cero.tipo);
  TEST_ASSERT_EQUAL_UINT8(0, cero.brilloPct);

  ComandoSemaforo medio = parsearComando("BRILLO:50");
  TEST_ASSERT_EQUAL(TipoComando::CONFIGURAR_BRILLO, medio.tipo);
  TEST_ASSERT_EQUAL_UINT8(50, medio.brilloPct);

  ComandoSemaforo max = parsearComando("BRILLO:100");
  TEST_ASSERT_EQUAL(TipoComando::CONFIGURAR_BRILLO, max.tipo);
  TEST_ASSERT_EQUAL_UINT8(100, max.brilloPct);

  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("BRILLO:").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("BRILLO:101").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("BRILLO:-5").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("BRILLO:abc").tipo);
  TEST_ASSERT_EQUAL(TipoComando::INVALIDO, parsearComando("BRILLO: 50").tipo);
}

int runUnityTests(void) {
  UNITY_BEGIN();
  RUN_TEST(test_parsea_comando_next);
  RUN_TEST(test_parsea_comando_set_estados_validos);
  RUN_TEST(test_parsea_comando_auto);
  RUN_TEST(test_parsea_comando_tiempos_validos);
  RUN_TEST(test_rechaza_comandos_invalidos_o_no_estrictos);
  RUN_TEST(test_parsea_comando_help);
  RUN_TEST(test_parsea_comando_brillo);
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
