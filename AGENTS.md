# Reglas de Trabajo y Aprendizaje (`AGENTS.md`)

## 1. Proceso y Continuidad
1. **Continuidad mínima entre sesiones:** Al iniciar una sesión, leer `docs/PLAN_APRENDIZAJE.md` para retomar exactamente desde el último punto pendiente sin necesidad de reexplicar el contexto.
2. **Revisión antes de cerrar etapas:** No asumir ni marcar una etapa o sesión como completada (`[x]`) hasta revisarla juntos y recibir confirmación explícita del usuario.
3. **Consistencia del repositorio:** Antes de cerrar cada paso, verificar que el firmware compila (`pio run`), que los tests pasan (`pio test -e native`) y que `docs/PLAN_APRENDIZAJE.md` refleja el estado real.
4. **Separación de documentos:**
   - `docs/PLAN_APRENDIZAJE.md`: hoja de ruta y checklist de avance.
   - `docs/ANOTACIONES.md`: únicamente dudas o temas postergados para revisar más adelante.
   - `AGENTS.md`: reglas activas de proceso y arquitectura para la IA.

## 2. Arquitectura y Estilo C++
5. **Organización por dominio dentro de `src/`:** Agrupar los módulos por función/dominio (ej. `src/semaforo/`) y aislar los adaptadores físicos en `src/esp32/` (sin usar `lib/` ni `include/` salvo necesidad explícita).
6. **Arquitectura en capas (HAL + 3 etapas):**
   - Mantener la **lógica de dominio** y los **controladores** en C++ puro, sin `#include <Arduino.h>` ni llamadas directas a pines, reloj (`millis`) o `Serial`.
   - Abstraer el hardware mediante interfaces HAL (`*_hardware.h`) y estructurar los controladores con un ciclo explícito de 3 etapas: **Leer → Actualizar → Aplicar**.
7. **Estilo C++ compacto:** Usar `#pragma once` en los headers y formato *header-only* (sin `.cpp` separado) para adaptadores simples como implementaciones HAL o mocks.

## 3. Pirámide de Testing
8. **Tres niveles de verificación:**
   - **Unitario (`pio test -e native`):** lógica de dominio pura en PC, sin placa.
   - **Integración con Mocks (`pio test -e native`):** controlador + `*Mock` en memoria, en subcarpetas bajo `test/` (ej. `test/test_controlador/`).
   - **E2E (`wokwi-cli --scenario test/e2e/...`):** validar el firmware real contra `diagram.json` al cerrar hitos funcionales (cuidando la cuota mensual de Wokwi CI).
