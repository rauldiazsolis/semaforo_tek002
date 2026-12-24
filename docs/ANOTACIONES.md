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
- [ ] **Autenticación en la Web Local:** Evaluar proteger `/api/comando` y `/api/config` con usuario/clave HTTP o token cuando la web salga de pruebas locales.
- [ ] **Parpadeo rápido de LEDs con BLE + WiFi (`setSleep(false)`):** Evaluar mitigaciones para picos de corriente RF en la línea de 3.3 V (capacitor `100–470 µF` entre `3V3` y `GND`, cable USB corto, o reducir potencia TX con `WiFi.setTxPower(WIFI_POWER_11dBm)`).
- [x] **Limpiar `src/main.cpp`:** Extraído `SistemaRedESP32` en `src/esp32/sistema_red_esp32.h`; `main.cpp` quedó con instanciación, `setup()` y `loop()`.
- [x] **Simplificar `obtenerNombreEstado()` en `SemaforoLogica`:** Quitado `"(Detenerse)"`, `"(Precaucion)"` y `"(Avanzar)"` (actualizados tests unitarios, integración y Wokwi E2E).
- [x] **Agregar `CanalSerial` (`ICanalComandos`):** Implementado en `src/esp32/canal_serial.h` (lectura no bloqueante byte a byte + `monitor_echo = yes` en `platformio.ini`) y registrado en `CanalMultiplexor`.
- [x] **Push en tiempo real para la Web Local:** Implementado push instantáneo por **SSE (`EventSource`)** usando `WiFiServer(81)` en `servidor_http.h` y `pagina_web.h`.
- [x] **Separar orquestación fuera de `SemaforoControlador`:** `SemaforoControlador` quedó solo con LEDs + `SemaforoLogica`; creados `CanalBoton` (`src/entrada/canal_boton.h`) y `AppCoordinador` (`src/app/app_coordinador.h`).
- [x] **Migrar `EstadoSemaforo` a `enum class : uint8_t`:** Reemplazado el `enum` clásico en `src/semaforo/semaforo_estado.h` por `enum class EstadoSemaforo : uint8_t` con el helper `siguienteEstado()` para cumplir la regla 11 de `AGENTS.md`.
- [x] **Ayuda (`HELP`) y mensajes de error en comandos:** Agregado `TipoComando::AYUDA` (`HELP` / `?`) y `ICanalComandos::notificarMensaje(...)` con respuesta dirigida en `CanalMultiplexor`, `CanalSerial` y `CanalBLE`, más feedback de error ante comandos inválidos y mensaje corto de bienvenida al iniciar Serial.
- [ ] **Captive Portal en modo AP (`Semaforo-Setup`):** Evaluar levantar un `DNSServer` (~2 KB Flash) en modo AP para que al conectarse desde el teléfono sugiera abrir automáticamente `http://192.168.4.1/`.
- [ ] **Convivencia BLE + TLS en `nodemcu-32s` vs `esp32-c3-supermini`:** En `nodemcu-32s` Bluedroid fragmenta el heap impidiendo el handshake TLS (~38 KB contiguos); evaluar encender BLE solo bajo demanda / en modo setup o validar convivencia simultánea con NimBLE en `esp32-c3-supermini`.
- [ ] **Integración con Home Assistant y múltiples dispositivos (`mosquitto.acl`):** Crear un usuario dedicado (ej. `homeassistant` / `admin`) con `topic readwrite dispositivos/#` en `mosquitto.acl` para no compartir credenciales de `semaforo1`, y evaluar MQTT Discovery de Home Assistant.
- [ ] **Web en Internet con transporte adaptable (cerca vs misma red vs Internet):** Analizar cómo suscribirse a eventos y controlar el semáforo desde una web alojada en Internet según el contexto: **Web Bluetooth** si está cerca, **HTTP/SSE** en la misma red (considerando restricciones HTTPS/Mixed Content), o **MQTT sobre WebSockets (`wss://`)** vía Caddy + Mosquitto en redes diferentes.
- [ ] **Compatibilidad con SmartLife / Tuya:** Investigar si un firmware propio en ESP32 puede integrarse como dispositivo en SmartLife/Tuya (limitaciones de protocolo propietario/Tuya SDK vs alternativas abiertas como Home Assistant o Matter).
- [ ] **Actualizaciones OTA (*Over-The-Air*):** Aprovechar las particiones A/B (`min_spiffs.csv`) para actualizar el firmware por WiFi local o descargando el `.bin` desde Lightsail sin cable USB.
- [ ] **MQTT *Last Will & Testament* (LWT) `online`/`offline`:** Configurar LWT en `esp_mqtt_client` para publicar automáticamente `"offline"` si el dispositivo pierde conexión o energía.
- [ ] **Credenciales MQTT en NVS (`ConfigSemaforo`):** Mover host, usuario y clave fuera de `mqtt_secreto.h` hacia NVS para configurar múltiples dispositivos (`semaforo2`, etc.) sin recompilar.
- [ ] **Modo nocturno (amarillo intermitente) y PWM (`ledc`):** Sumar estado/comando de destello amarillo y control de brillo por PWM en `HardwareESP32`.
- [ ] **Tests `native` para protocolo MQTT + Watchdog (WDT):** Extraer armado de tópicos/payloads MQTT a C++ puro testeable en PC y agregar *hardware watchdog* para operación continua 24/7.
- [ ] **mDNS en red local (`http://semaforo.local/`):** Evitar depender de recordar la IP asignada por DHCP del router al abrir la web local.

