# Anotaciones y Temas para Revisar Después

Lista de dudas, observaciones e ideas que surgen durante el aprendizaje para profundizar más adelante.

---

## Pendientes de `esp32-c3-supermini` / BLE (fuera de alcance hasta tener la placa)
- [ ] **Convivencia BLE + TLS en `nodemcu-32s` vs `esp32-c3-supermini`:** En `nodemcu-32s` Bluedroid fragmenta el heap impidiendo el handshake TLS (~38 KB contiguos); evaluar encender BLE solo bajo demanda / en modo setup o validar convivencia simultánea con NimBLE en `esp32-c3-supermini`.
- [ ] **Bug menor en `canal_ble.h` (`NOCTURNO`):** Agregar `case EstadoSemaforo::NOCTURNO: return "NOCTURNO";` en `nombreCortoEstado()` (hoy reportaría `"DESCONOCIDO"` por BLE).
- [ ] **Comando `ESTADO` y reenvío al conectar Serial (`USB-CDC`):** En `esp32-c3-supermini` el arranque ocurre antes de abrir el Monitor Serie y se pierden las líneas iniciales; evaluar comando `ESTADO`/`STATUS` y reenviar estado/ayuda al detectar conexión/reconexión (`if (Serial)`).

---

## Arquitectura y Refactors Completados
- [x] **Mover `boton_debounce.h` fuera de `src/semaforo/`:** Movido a `src/entrada/boton.h` con soporte de `LONG_CLICK` (queda pendiente en el futuro evaluar soporte para múltiples botones/array).
- [x] **Particiones Flash al combinar BLE + WiFi (`nodemcu-32s`):** Activado `board_build.partitions = min_spiffs.csv` en `platformio.ini` (1.96 MB por partición OTA A/B).
- [x] **Canal multiplexor (`canal_multiplexor.h`):** Combinar múltiples `ICanalComandos` (ej. `CanalBLE` + `CanalWeb` + `CanalMQTT`) bajo una sola interfaz para que `SemaforoControlador` no necesite cambios al sumar canales.
- [x] **Limpiar `src/main.cpp`:** Extraído `SistemaRedESP32` en `src/esp32/sistema_red_esp32.h`; `main.cpp` quedó con instanciación, `setup()` y `loop()`.
- [x] **Simplificar `obtenerNombreEstado()` en `SemaforoLogica`:** Quitado `"(Detenerse)"`, `"(Precaucion)"` y `"(Avanzar)"` (actualizados tests unitarios, integración y Wokwi E2E).
- [x] **Agregar `CanalSerial` (`ICanalComandos`):** Implementado en `src/esp32/canal_serial.h` (lectura no bloqueante byte a byte + `monitor_echo = yes` en `platformio.ini`) y registrado en `CanalMultiplexor`.
- [x] **Push en tiempo real para la Web Local:** Implementado push instantáneo por **SSE (`EventSource`)** usando `WiFiServer(81)` en `servidor_http.h` y `pagina_web.h`.
- [x] **Separar orquestación fuera de `SemaforoControlador`:** `SemaforoControlador` quedó solo con LEDs + `SemaforoLogica`; creados `CanalBoton` (`src/entrada/canal_boton.h`) y `AppCoordinador` (`src/app/app_coordinador.h`).
- [x] **Migrar `EstadoSemaforo` a `enum class : uint8_t`:** Reemplazado el `enum` clásico en `src/semaforo/semaforo_estado.h` por `enum class EstadoSemaforo : uint8_t` con el helper `siguienteEstado()` para cumplir la regla 11 de `AGENTS.md`.
- [x] **Ayuda (`HELP`) y mensajes de error en comandos:** Agregado `TipoComando::AYUDA` (`HELP` / `?`) y `ICanalComandos::notificarMensaje(...)` con respuesta dirigida en `CanalMultiplexor`, `CanalSerial` y `CanalBLE`, más feedback de error ante comandos inválidos y mensaje corto de bienvenida al iniciar Serial.
- [x] **Setup embebido mínimo vs UI rica en Internet (`wss://`):** Web embebida liviana para setup/AP y panel remoto completo en `web/index.html` (GitHub Pages) por `wss://mqtt.contax.ar:443/mqtt` (Sesión 15).

