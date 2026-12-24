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
- [ ] **Sesión 6:** Variante Multi-Placa (`ESP32-C3 SuperMini`)
- [x] **Sesión 7:** Dominio por Comandos y Bluetooth Low Energy (BLE)
- [x] **Sesión 8:** WiFi No Bloqueante (STA/AP) y Persistencia NVS (`Preferences`)
- [x] **Sesión 9:** Web Server Local (API REST, Mini Web y HTTPS Autofirmado)
- [ ] **Sesión 10:** Control Remoto por Internet con MQTT sobre TLS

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
- [ ] Validar en placa física ESP32-C3 SuperMini (`pio run -e esp32-c3-supermini -t upload`)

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

