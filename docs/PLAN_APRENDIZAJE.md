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

- [ ] Agregar `[env:esp32-c3-supermini]` en `platformio.ini` con `-Iboards/esp32-c3-supermini` y soporte USB-CDC
- [ ] Organizar variantes en `boards/<variante>/` (`pines.h`, `diagram.json`, `wokwi.toml`) y renombrar `test_circuito_nodemcu32s.yaml`
- [ ] Configurar `.clangd` / `compile_commands.json` para resolver `pines.h`
- [ ] Crear `test/e2e/test_circuito_c3.yaml` y validar ambas variantes en `wokwi-cli`
- [ ] Verificar compilación de ambos entornos (`pio run -e nodemcu-32s` y `pio run -e esp32-c3-supermini`) y `pio test -e native`
- [ ] Validar en placa física ESP32-C3 SuperMini (`pio run -e esp32-c3-supermini -t upload`)

