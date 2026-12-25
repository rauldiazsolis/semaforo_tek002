# Anotaciones y Temas para Revisar Después

Lista de dudas, observaciones e ideas que surgen durante el aprendizaje para profundizar más adelante.

---

## PlatformIO y el IDE
- [ ] **Barra de tareas de PlatformIO (barra inferior):** Entender cómo manejar y configurar los botones/tasks de PlatformIO (Build `✓`, Upload `→`, Clean, Test `🧪`, Monitor serie, selector de entorno `Default (semaforo_tek002)` y puerto `Auto`), especialmente por qué el botón Test falló al estar seleccionado el entorno por defecto (`nodemcu-32s` en lugar de `native`).
- [ ] **Gestión de puertos serie (`Auto` vs. selección manual):** Revisar cómo decide PlatformIO el puerto (`Auto`, selector de la barra inferior, flags `--upload-port`/`--test-port` y opciones en `platformio.ini` como filtros por VID:PID) cuando conviven puertos virtuales (Bluetooth) con el adaptador USB del ESP32, y cómo evitar conflictos por puerto ocupado con el Serial Monitor.

---

## Arquitectura y Refactors Pendientes
- [x] **Mover `boton_debounce.h` fuera de `src/semaforo/`:** Movido a `src/entrada/boton.h` con soporte de `LONG_CLICK` (queda pendiente en el futuro evaluar soporte para múltiples botones/array).
- [x] **Particiones Flash al combinar BLE + WiFi (`nodemcu-32s`):** Activado `board_build.partitions = min_spiffs.csv` en `platformio.ini` (1.96 MB por partición OTA A/B).
- [x] **Canal multiplexor (`canal_multiplexor.h`):** Combinar múltiples `ICanalComandos` (ej. `CanalBLE` + `CanalWeb` + `CanalMQTT`) bajo una sola interfaz para que `SemaforoControlador` no necesite cambios al sumar canales.
- [ ] **Parpadeo rápido de LEDs con BLE + WiFi (`setSleep(false)`):** Evaluar mitigaciones para picos de corriente RF en la línea de 3.3 V (capacitor `100–470 µF` entre `3V3` y `GND`, cable USB corto, o reducir potencia TX con `WiFi.setTxPower(WIFI_POWER_11dBm)`).
- [x] **Limpiar `src/main.cpp`:** Extraído `SistemaRedESP32` en `src/esp32/sistema_red_esp32.h`; `main.cpp` quedó con instanciación, `setup()` y `loop()`.
- [x] **Simplificar `obtenerNombreEstado()` en `SemaforoLogica`:** Quitado `"(Detenerse)"`, `"(Precaucion)"` y `"(Avanzar)"` (actualizados tests unitarios, integración y Wokwi E2E).
- [x] **Agregar `CanalSerial` (`ICanalComandos`):** Implementado en `src/esp32/canal_serial.h` (lectura no bloqueante byte a byte + `monitor_echo = yes` en `platformio.ini`) y registrado en `CanalMultiplexor`.
- [x] **Push en tiempo real para la Web Local:** Implementado push instantáneo por **SSE (`EventSource`)** usando `WiFiServer(81)` en `servidor_http.h` y `pagina_web.h`.
- [x] **Separar orquestación fuera de `SemaforoControlador`:** `SemaforoControlador` quedó solo con LEDs + `SemaforoLogica`; creados `CanalBoton` (`src/entrada/canal_boton.h`) y `AppCoordinador` (`src/app/app_coordinador.h`).
- [x] **Migrar `EstadoSemaforo` a `enum class : uint8_t`:** Reemplazado el `enum` clásico en `src/semaforo/semaforo_estado.h` por `enum class EstadoSemaforo : uint8_t` con el helper `siguienteEstado()` para cumplir la regla 11 de `AGENTS.md`.
- [x] **Ayuda (`HELP`) y mensajes de error en comandos:** Agregado `TipoComando::AYUDA` (`HELP` / `?`) y `ICanalComandos::notificarMensaje(...)` con respuesta dirigida en `CanalMultiplexor`, `CanalSerial` y `CanalBLE`, más feedback de error ante comandos inválidos y mensaje corto de bienvenida al iniciar Serial.
- [ ] **Convivencia BLE + TLS en `nodemcu-32s` vs `esp32-c3-supermini`:** En `nodemcu-32s` Bluedroid fragmenta el heap impidiendo el handshake TLS (~38 KB contiguos); evaluar encender BLE solo bajo demanda / en modo setup o validar convivencia simultánea con NimBLE en `esp32-c3-supermini`.
- [ ] **Compatibilidad con SmartLife / Tuya:** Investigar si un firmware propio en ESP32 puede integrarse como dispositivo en SmartLife/Tuya (limitaciones de protocolo propietario/Tuya SDK vs alternativas abiertas como Home Assistant o Matter).
- [ ] **Tests `native` para protocolo MQTT + Watchdog (WDT):** Extraer armado de tópicos/payloads MQTT a C++ puro testeable en PC y agregar *hardware watchdog* para operación continua 24/7.
- [ ] **Keepalive MQTT configurable:** Hacer que `cfg.session.keepalive` (hoy fijado en `15 s` para pruebas rápidas de LWT) dependa del entorno (`platformio.ini`) o de configuración en NVS (ej. más alto en producción para menor tráfico).
- [ ] **Setup embebido mínimo vs UI rica en Internet (`wss://`):** Mantener la web embebida del ESP32 liviana para configuración offline/AP y alojar la UI completa en Internet comunicando por MQTT sobre WebSockets (`wss://`) para evitar bloqueos *Mixed Content* (detallar en Sesión 15).
- [ ] **Evitar lectura NVS en cada evento SSE:** Hoy `enviarEventoSse()` en `servidor_http.h` llama a `almacen.cargar(cfg)` en cada cambio de estado; evaluar mantener los tiempos cacheados en memoria.
- [ ] **Estrategia de guardado en NVS (`dirty` diferido + separar dominios):** Guardar de inmediato cambios críticos/poco frecuentes (`WIFI:`, `MQTT:`), usar `dirty` + debounce (~2–5 s) para cambios frecuentes (estado/brillo/slider) para cuidar la flash, y evaluar separar namespaces NVS (red vs semáforo).
- [ ] **Bug menor en `canal_ble.h` (`NOCTURNO`):** Agregar `case EstadoSemaforo::NOCTURNO: return "NOCTURNO";` en `nombreCortoEstado()` (hoy reportaría `"DESCONOCIDO"` por BLE).
- [ ] **Renombrar `mqtt_secreto.h` → `mqtt_ca_cert.h` versionado en Git:** Como solo contiene el certificado raíz público ISRG Root X1, ya no hace falta archivo local ignorado por Git.
- [ ] **Revisar modelo de credenciales/tópicos MQTT al integrar HA/SH:** Reevaluar si conviene `1 usuario` dueño para varias placas vs `1 credencial` por placa, y si el prefijo `dispositivos/` debería ser configurable en NVS cuando integremos Home Assistant / Smart Home.
- [ ] **Reemplazar HTTP Basic Auth por login HTML propio con Logout:** Evaluar formulario de login con cookie/token (permite Logout real en navegador y funciona dentro del Captive Portal de `MODO_AP` si se decide exigir auth también en acceso físico al AP).

