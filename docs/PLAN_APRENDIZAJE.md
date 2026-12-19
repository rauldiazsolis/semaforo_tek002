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

- [ ] **Sesión 1:** Entorno `native` y Tests Unitarios sin placa
- [ ] **Sesión 2:** Capa Intermedia (HAL) y Loop de 3 Etapas
- [ ] **Sesión 3:** Tests de Integración con `HardwareMock`
- [ ] **Sesión 4:** Tests E2E con Wokwi (`test_circuito.yaml`)
- [ ] **Sesión 5:** Hardware Real y Reglas de Trabajo para la IA

---

## Sesión 1: Entorno `native` y Tests Unitarios sin placa
**Objetivo:** Ejecutar `test_semaforo.cpp` en PC en menos de 1 segundo sin conectar el ESP32.

- [ ] Verificar/instalar compilador C++ local en Windows (`g++`)
- [ ] Agregar `[env:native]` en `platformio.ini` manteniendo `[env:nodemcu-32s]`
- [ ] Adaptar `test/test_semaforo.cpp` con `#ifdef ARDUINO` / `int main()` para que sea portable
- [ ] Ejecutar `pio test -e native` y verificar que pasan los 3 tests
- [ ] Hacer commit: `test: add native environment for hardware-free unit tests`

---

## Sesión 2: Capa Intermedia (HAL) y Loop de 3 Etapas
**Objetivo:** Desacoplar `main.cpp` mediante `IHardwareSemaforo` y `SemaforoControlador` con ciclo **Leer → Actualizar → Aplicar**.

- [ ] Diseñar interfaz `IHardwareSemaforo` (`leerBoton`, `tiempoActualMs`, `escribirLeds`, `imprimirEstado`)
- [ ] Crear `SemaforoControlador` con `iniciar()` y `tick()` (3 etapas)
- [ ] Implementar `HardwareESP32` encapsulando llamadas a Arduino
- [ ] Simplificar `src/main.cpp` para usar el controlador
- [ ] Verificar compilación con `pio run`
- [ ] Hacer commit: `refactor: introduce HAL interface and 3-stage SemaforoControlador`

---

## Sesión 3: Tests de Integración con `HardwareMock`
**Objetivo:** Probar en PC el ciclo de 3 etapas y el mapeo de estados a LEDs/Serial usando un mock en memoria.

- [ ] Crear `HardwareMock` implementando `IHardwareSemaforo` en memoria
- [ ] Escribir tests de integración (estado inicial, rebote ignorado, pulsaciones válidas y ciclo completo)
- [ ] Ejecutar `pio test -e native` y verificar que pasan unitarios + integración
- [ ] Hacer commit: `test: add integration tests for SemaforoControlador using HardwareMock`

---

## Sesión 4: Tests E2E con Wokwi (`test_circuito.yaml`)
**Objetivo:** Ejecutar pruebas automatizadas de extremo a extremo contra el circuito virtual en `diagram.json`.

- [ ] Instalar `wokwi-cli` y verificar autenticación (`user.tok` / `WOKWI_CLI_TOKEN`)
- [ ] Compilar firmware (`pio run`) y ejecutar `wokwi-cli --scenario test_circuito.yaml`
- [ ] Ampliar `test_circuito.yaml` (ciclo completo `ROJO` → `AMARILLO` → `VERDE` → `ROJO` y caso de rebote)
- [ ] Hacer commit: `test: configure wokwi-cli and complete E2E circuit scenario`

---

## Sesión 5: Hardware Real y Reglas de Trabajo para la IA
**Objetivo:** Validar en placa física y documentar las reglas del workspace para futuras sesiones y proyectos.

- [ ] Subir firmware al ESP32 real (`pio run -t upload`) y validar funcionamiento
- [ ] Crear reglas de trabajo para la IA en el workspace (arquitectura HAL, pirámide de tests, flujo Git)
- [ ] Validar las reglas con un cambio pequeño guiado por la IA
- [ ] Hacer commit: `docs: add workspace AI rules for embedded architecture and testing`

