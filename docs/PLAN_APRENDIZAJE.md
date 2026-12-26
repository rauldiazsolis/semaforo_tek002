# Plan de Aprendizaje: Arquitectura, Testing y Reglas IA en ESP32

Este documento registra el plan de aprendizaje y el avance paso a paso del proyecto `semaforo_tek002`. Se actualiza al completar cada tarea para mantener el contexto entre sesiones.

---

## Mapa de la Arquitectura y Pirámide de Testing

| Capa | Responsabilidad | Cómo se prueba | Equivalente Web |
| :--- | :--- | :--- | :--- |
| **1. Lógica pura** (`SemaforoLogica`) | Reglas de negocio (debounce, máquina de estados) sin dependencias de hardware | Tests unitarios en PC (`native`) | Tests unitarios de dominio |
| **2. Orquestación** (`SemaforoControlador` + `IHardwareSemaforo`) | Ciclo de 3 etapas (**Leer → Actualizar → Aplicar**) | Tests de integración en PC con `HardwareMock` | Tests de servicios/controladores con mocks |
| **3. Adaptador físico** (`HardwareESP32` + `main.cpp`) | Llamadas reales a `digitalRead`, `digitalWrite`, `millis`, `Serial` | **E2E en Wokwi** (`test_circuito.yaml`) + prueba en placa física | **Playwright** (E2E) |

---

## Progreso General

- [x] **Sesión 1:** Entorno `native` y Tests Unitarios sin placa
- [x] **Sesión 2:** Capa Intermedia (HAL) y Loop de 3 Etapas
- [x] **Sesión 3:** Tests de Integración con `HardwareMock`
- [x] **Sesión 4:** Tests E2E con Wokwi (`test_circuito.yaml`)
- [x] **Sesión 5:** Hardware Real y Reglas de Trabajo para la IA
- [x] **Sesión 6:** Variante Multi-Placa (`ESP32-C3 SuperMini`)
- [x] **Sesión 7:** Dominio por Comandos y Bluetooth Low Energy (BLE)
- [x] **Sesión 8:** WiFi No Bloqueante (STA/AP) y Persistencia NVS (`Preferences`)
- [x] **Sesión 9:** Web Server Local (API REST, Mini Web y HTTPS Autofirmado)
- [x] **Sesión 10:** Control Remoto por Internet con MQTT sobre TLS
- [x] **Sesión 11:** MQTT *Last Will & Testament* (LWT) `online`/`offline`
- [x] **Sesión 12:** Descubrimiento y UX en Red Local (`mDNS` + `Captive Portal`)
- [x] **Sesión 13:** Modo Nocturno (amarillo intermitente) y Brillo PWM (`ledc`)
- [x] **Sesión 14:** Administración y Seguridad (MQTT en NVS, OTA y Auth Web)
- [x] **Sesión 15:** Web en Internet con transporte adaptable
- [x] **Sesión 16:** Integración con Home Assistant (`mosquitto.acl` + MQTT Discovery)
- [ ] **Sesión 17:** Robustez y Operación 24/7 (`NVS`, `WDT`, `Keepalive` y `SSE`)
- [ ] **Sesión 18:** Seguridad y UX Web Avanzada (`Login HTML` y modelo MQTT)
- [ ] **Sesión 19:** Hardware, Ecosistema y Herramientas (`RF`, `Tuya`, `PlatformIO`)

---

## Sesión 1: Entorno `native` y Tests Unitarios sin placa
**Objetivo:** Ejecutar `test_semaforo.cpp` en PC en menos de 1 segundo sin conectar el ESP32.

- [x] Verificar/instalar compilador C++ local en Windows (`g++`)
- [x] Agregar `[env:native]` en `platformio.ini` manteniendo `[env:nodemcu-32s]`
- [x] Adaptar `test/test_semaforo.cpp` con `#ifdef ARDUINO` / `int main()` para que sea portable
- [x] Ejecutar `pio test -e native` y verificar que pasan los 3 tests
- [x] Hacer commit: `test: add native environment for hardware-free unit tests`

---

## Sesión 2: Capa Intermedia (HAL) y Loop de 3 Etapas
**Objetivo:** Desacoplar `main.cpp` mediante `IHardwareSemaforo` y `SemaforoControlador` con ciclo **Leer → Actualizar → Aplicar**.

- [x] Diseñar interfaz `IHardwareSemaforo` (`leerBoton`, `tiempoActualMs`, `escribirLeds`, `imprimirEstado`)
- [x] Crear `SemaforoControlador` con `iniciar()` y `tick()` (3 etapas)
- [x] Implementar `HardwareESP32` encapsulando llamadas a Arduino
- [x] Simplificar `src/main.cpp` para usar el controlador
- [x] Verificar compilación con `pio run`
- [x] Hacer commit: `refactor: introduce HAL interface and 3-stage SemaforoControlador`

---

## Sesión 3: Tests de Integración con `HardwareMock`
**Objetivo:** Probar en PC el ciclo de 3 etapas y el mapeo de estados a LEDs/Serial usando un mock en memoria.

- [x] Crear `HardwareMock` implementando `IHardwareSemaforo` en memoria
- [x] Escribir tests de integración (estado inicial, rebote ignorado, pulsaciones válidas y ciclo completo)
- [x] Ejecutar `pio test -e native` y verificar que pasan unitarios + integración
- [x] Hacer commit: `test: add integration tests for SemaforoControlador using HardwareMock`

---

## Sesión 4: Tests E2E con Wokwi (`test_circuito.yaml`)
**Objetivo:** Ejecutar pruebas automatizadas de extremo a extremo contra el circuito virtual en `diagram.json`.

- [x] Instalar `wokwi-cli` y verificar autenticación (`user.tok` / `WOKWI_CLI_TOKEN`)
- [x] Compilar firmware (`pio run`) y ejecutar `wokwi-cli --scenario test_circuito.yaml`
- [x] Ampliar `test_circuito.yaml` (ciclo completo `ROJO` → `AMARILLO` → `VERDE` → `ROJO` y caso de rebote)
- [x] Hacer commit: `test: configure wokwi-cli and complete E2E circuit scenario`

---

## Sesión 5: Hardware Real y Reglas de Trabajo para la IA
**Objetivo:** Validar en placa física y documentar las reglas del workspace para futuras sesiones y proyectos.

- [x] Subir firmware al ESP32 real (`pio run -t upload`) y validar funcionamiento
- [x] Crear reglas de trabajo para la IA en el workspace (arquitectura HAL, pirámide de tests, flujo Git)
- [x] Validar las reglas con la revisión de consistencia del repositorio
- [x] Hacer commit: `docs: add workspace AI rules for embedded architecture and testing`

---

## Sesión 6: Variante Multi-Placa (`ESP32-C3 SuperMini`)
**Objetivo:** Soportar `ESP32-C3 SuperMini` manteniendo un único programa (`src/main.cpp`), inyectando pines por entorno desde `boards/<variante>/pines.h`, con su propio diagrama Wokwi y escenario E2E.

- [x] Agregar `[env:esp32-c3-supermini]` en `platformio.ini` con `-Iboards/esp32-c3-supermini` y soporte USB-CDC
- [x] Organizar variantes en `boards/<variante>/` (`pines.h`, `diagram.json`, `wokwi.toml`) y renombrar `test_circuito_nodemcu32s.yaml`
- [x] Configurar `.clangd` / `compile_commands.json` para resolver `pines.h`
- [x] Crear `test/e2e/test_circuito_c3.yaml` y validar ambas variantes en `wokwi-cli`
- [x] Verificar compilación de ambos entornos (`pio run -e nodemcu-32s` y `pio run -e esp32-c3-supermini`) y `pio test -e native`
- [x] Validar en placa física ESP32-C3 SuperMini (`pio run -e esp32-c3-supermini -t upload`) — validado con 2 placas (`semaforo-8040` y `semaforo-2b78`) junto a `nodemcu-32s` (`semaforo-4774`)

---

## Sesión 7: Dominio por Comandos y Bluetooth Low Energy (BLE)
**Objetivo:** Extender el dominio en C++ puro para aceptar comandos externos sin acoplarse al transporte, e implementar un canal BLE GATT compatible con ambas placas.

- [x] Diseñar parser estricto (`semaforo_comando.*`) y extraer `EstadoSemaforo` (`semaforo_estado.h`) con tests unitarios en `native`
- [x] Extender `SemaforoLogica` con comandos (`NEXT`, `SET`, `AUTO`, `TIEMPOS`) y modo automático (`1500/1000/1500 ms`), y separar `BotonDebounce` con click simple y doble click (`25 ms` / `220 ms`)
- [x] Integrar recepción de comandos y notificación de cambios en `SemaforoControlador` (tests con mock en `native`)
- [x] Implementar adaptador BLE GATT en `src/esp32/` (característica *Write* para comandos y *Notify* para estado actual)
- [x] Verificar compilación multi-placa y probar en hardware real con app BLE (ej. *nRF Connect*) sin bloquear el botón físico

---

## Sesión 8: WiFi No Bloqueante (STA/AP) y Persistencia NVS (`Preferences`)
**Objetivo:** Conectar el ESP32 a WiFi sin bloquear el loop principal, guardar configuración en flash (NVS) y ofrecer fallback a Access Point.

- [x] Implementar módulo de persistencia en NVS (`Preferences`) para credenciales WiFi y tiempos del semáforo e integrarlo en arranque y cambios explícitos
- [x] Diseñar máquina de estados WiFi no bloqueante (intento STA → fallback a modo AP `Semaforo-Setup`) con adaptador `HardwareWifiESP32` y tests en `native`
- [x] Conectar `WifiGestor` en `main.cpp` y permitir configurar credenciales WiFi por BLE (y/o Serial) persistiendo en NVS
- [x] Validar en placa física reconexión automática, fallback a AP y convivencia con el botón físico y BLE

---

## Sesión 9: Web Server Local (API REST, Mini Web y HTTPS Autofirmado)
**Objetivo:** Exponer una pequeña web de control y configuración en la red local, primero sobre HTTP y luego experimentando con HTTPS autofirmado.

- [x] Crear serialización de estado y parseo de comandos/configuración en C++ puro con tests en `native`
- [x] Levantar Web Server HTTP local con endpoints REST (`/api/estado`, `/api/comando`, `/api/config`)
- [x] Servir mini interfaz web embebida (HTML/JS ligero) para controlar el semáforo y editar configuración
- [x] Habilitar HTTPS con certificado autofirmado (`esp_https_server`), medir consumo de heap/RAM y analizar sus limitaciones en navegadores (verificado límite de RAM `mbedtls` con BLE+WiFi; dejado con `#define USAR_HTTPS 0`)

---

## Sesión 10: Control Remoto por Internet con MQTT sobre TLS
**Objetivo:** Controlar y monitorear el semáforo desde cualquier lugar a través de Internet usando un broker MQTT seguro (TLS).

- [x] Configurar broker MQTT en la nube (TLS puerto `8883`) y validar conexión segura con certificado raíz (CA) desde el ESP32
- [x] Publicar cambios de estado del semáforo y suscribirse al tópico de comandos reutilizando el parser del dominio
- [x] Probar control y monitoreo remoto por Internet (cliente MQTT / panel web)
- [x] Validación integral en placa física: botón físico + BLE + Web local + MQTT operando en conjunto (validado botón + Serial + Web SSE + MQTT TLS en `nodemcu-32s` con `-DUSAR_BLE=0`; `esp32-c3-supermini` queda con `-DUSAR_BLE=1`)

---

## Sesión 11: MQTT *Last Will & Testament* (LWT) `online`/`offline`
**Objetivo:** Detectar desconexiones y cortes de energía del dispositivo publicando automáticamente su disponibilidad en MQTT (`retain=true`).

- [x] Configurar LWT (`"offline"`, `retain=true`) y publicación `"online"` en `dispositivos/<usuario>/semaforo/disponibilidad` (`keepalive = 15 s`), validado en `nodemcu-32s` con MQTT Explorer

---

## Sesión 12: Descubrimiento y UX en Red Local (`mDNS` + `Captive Portal`)
**Objetivo:** Facilitar el acceso a la web local tanto en red doméstica (`http://semaforo.local/`) como al conectarse al modo AP (`Semaforo-Setup`).

- [x] **mDNS (`http://semaforo1.local/`):** Integrar `ESPmDNS` (`_http._tcp`) en modo STA usando `MQTT_USUARIO` (fallback `"semaforo"`) y validar acceso por nombre en PC/móvil junto con SSE y API REST
- [x] **Captive Portal en modo AP (`Semaforo-Setup`):** Levantar `DNSServer` no bloqueante solo en modo AP redirigiendo a `192.168.4.1`, y validar desde teléfono

---

## Sesión 13: Modo Nocturno (amarillo intermitente) y Brillo PWM (`ledc`)
**Objetivo:** Sumar un modo de destello amarillo en el dominio y control de brillo de LEDs por PWM en `HardwareESP32`.

- [x] **Modo nocturno:** Extender el dominio (`EstadoSemaforo`, parser de comandos, `SemaforoLogica`) con tests en `native`, exponerlo en Serial/Web/MQTT y validar en `nodemcu-32s`
- [x] **Brillo PWM (`ledc`):** Implementar salida PWM en `HardwareESP32` sin romper la API HAL ni Wokwi, exponer control de brillo y validar en placa física

---

## Sesión 14: Administración y Seguridad (MQTT en NVS, OTA y Auth Web)
**Objetivo:** Dejar el dispositivo administrable sin recompilar, actualizable sin cable USB y protegido en su web local.

- [x] **Credenciales MQTT en NVS (`ConfigSemaforo`):** Sacar host, puerto, usuario y clave de `mqtt_secreto.h` hacia NVS (sin fallback), configurar por Serial/BLE (`MQTT:...` / `MQTT:CLEAR`) con tests en `native` y validar reconexión en `nodemcu-32s`
- [x] **Identidad única multi-dispositivo (`semaforo-<4 hex MAC>`):** Unificar `deviceId` derivado de los últimos 4 hex de la MAC para AP (`Semaforo-XXXX`), mDNS (`semaforo-xxxx.local`) y tópico MQTT (`dispositivos/<usuario>/<deviceId>/semaforo/...`) bajo el ACL `dispositivos/%u/#`
- [x] **Actualizaciones OTA (*Over-The-Air*):** Aprovechar `min_spiffs.csv` para OTA local por WiFi (`ArduinoOTA` sobre `semaforo-xxxx.local:3232`) y validar arranque preservando NVS
- [x] **Autenticación en la Web Local:** Proteger `/`, `/api/estado`, `/api/comando` y `/api/config` con HTTP Basic Auth en STA (credenciales en NVS vía `WEB:<user>,<pass>` / `WEB:CLEAR`, `MODO_AP` abierto para Captive Portal) y validar `200`/`401` en `nodemcu-32s`

---

## Sesión 15: Web en Internet con transporte adaptable
**Objetivo:** Controlar y monitorear el semáforo desde una web alojada en Internet eligiendo el transporte según el contexto.

- [x] **MQTT sobre WebSockets (`wss://`) en Lightsail:** Habilitar `wss://` vía Caddy + Mosquitto (`wss://mqtt.contax.ar:443/mqtt` + `127.0.0.1:9001` + `MemoryMax`) y validar conexión desde MQTT Explorer
- [x] **Cliente web adaptable:** Implementado cliente web estático `web/index.html` por `wss://mqtt.contax.ar:443/mqtt` (multi-dispositivo, LWT, brillo PWM y logout real) publicado vía GitHub Pages

---

## Sesión 16: Integración con Home Assistant (`mosquitto.acl` + MQTT Discovery)
**Objetivo:** Integrar el semáforo (y futuros dispositivos) con Home Assistant sin compartir credenciales individuales.

- [x] **Usuario dedicado en `mosquitto.acl`:** Crear credenciales de integración (`topic readwrite dispositivos/#`) para no compartir las de `semaforo1` (validado con `homeassistant` en MQTT Explorer)
- [x] **MQTT Discovery en el firmware:** Publicar configuración JSON (`retain=true`) enlazada a estado, comando y LWT (`src/mqtt/ha_discovery.h` con tests `native`), validado en `nodemcu-32s` y MQTT Explorer (`homeassistant`)

---

## Sesión 17: Robustez y Operación 24/7 (`NVS`, `WDT`, `Keepalive` y `SSE`)
**Objetivo:** Optimizar la durabilidad de la flash, la estabilidad continua y el desacoplamiento de pruebas en PC.

- [ ] **Estrategia NVS (`dirty` diferido + namespaces):** Guardar de inmediato credenciales (`WIFI:`, `MQTT:`, `WEB:`), diferir con debounce (~2–5 s) cambios frecuentes (estado/brillo) para cuidar la flash y separar namespaces (red vs semáforo)
- [ ] **Hardware Watchdog (WDT) + tests `native` MQTT:** Agregar *watchdog* para operación 24/7 y extraer el armado restante de tópicos/payloads MQTT a C++ puro testeable en PC
- [ ] **Reconexión limpia MQTT tras caída de WiFi:** Loguear `MaxAllocHeap` y código de error en `MQTT_EVENT_ERROR`, y evaluar `destruirCliente()` en `detenerCliente()` (evitar reutilizar handle TLS atascado tras `stop()` → `start()`)
- [ ] **Keepalive MQTT configurable:** Hacer que `cfg.session.keepalive` (hoy `15 s` fijo) dependa del entorno (`platformio.ini`) o de NVS
- [ ] **Cache de tiempos en SSE:** Evitar que `enviarEventoSse()` en `servidor_http.h` lea NVS (`almacen.cargar(cfg)`) en cada cambio de estado

---

## Sesión 18: Seguridad y UX Web Avanzada (`Login HTML` y modelo MQTT)
**Objetivo:** Mejorar la experiencia de autenticación web y revisar el modelo de credenciales/tópicos MQTT.

- [ ] **Login HTML propio con Logout:** Reemplazar HTTP Basic Auth por formulario HTML con cookie/token (permite Logout real en navegador y es compatible con el Captive Portal de `MODO_AP`)
- [ ] **Modelo de credenciales y tópicos MQTT:** Reevaluar 1 usuario dueño para varias placas vs 1 credencial por placa, y si conviene un prefijo de tópicos configurable en NVS (para HA/SH)

---

## Sesión 19: Hardware, Ecosistema y Herramientas (`RF`, `Tuya`, `PlatformIO`)
**Objetivo:** Cerrar las dudas de alimentación, integraciones propietarias y uso diario de PlatformIO.

- [ ] **Mitigación de picos RF (`setSleep(false)`):** Evaluar capacitor (`100–470 µF` entre `3V3` y `GND`), cable USB corto o `WiFi.setTxPower(WIFI_POWER_11dBm)` ante parpadeo rápido de LEDs
- [ ] **Compatibilidad con SmartLife / Tuya:** Investigación conceptual sobre Tuya SDK propietario vs alternativas abiertas (Home Assistant / Matter)
- [ ] **PlatformIO IDE y puertos serie:** Repasar botones/tasks de la barra inferior (`nodemcu-32s` vs `native`) y selección de puerto (`Auto` vs manual / filtros por VID:PID)

