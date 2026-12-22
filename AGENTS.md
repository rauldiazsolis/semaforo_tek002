# Reglas de Trabajo y Aprendizaje (`AGENTS.md`)

## 1. Proceso y Continuidad
1. **Continuidad mínima entre sesiones:** Al iniciar una sesión, leer `docs/PLAN_APRENDIZAJE.md` para retomar exactamente desde el último punto pendiente sin necesidad de reexplicar el contexto.
2. **Revisión antes de cerrar etapas:** No asumir ni marcar una etapa o sesión como completada (`[x]`) hasta revisarla juntos y recibir confirmación explícita del usuario.
3. **Consistencia del repositorio:** Antes de cerrar cada paso, verificar que el firmware compila (`pio run`), que los tests pasan (`pio test -e native`) y que `docs/PLAN_APRENDIZAJE.md` refleja el estado real.
4. **Ritmo incremental y revisión antes de commitear:**
   - Avanzar una etapa acotada por vez: **diseño → implementación + tests → revisión del usuario → commit**.
   - Nunca hacer `git commit` automáticamente tras editar; esperar confirmación explícita luego de la revisión.
   - No adelantarse a agregar abstracciones o funcionalidades (ej. persistencia, refactors amplios) antes de la etapa en que se necesiten.
5. **Criterio técnico honesto:** Discutir y señalar con franqueza cuando una propuesta tenga un problema técnico o una alternativa más simple, en lugar de aceptarla automáticamente.
6. **Flujo Git por sesión:** Trabajar cada sesión en su propio branch (`feat/sesion-N-...`) desde `main` y hacer merge local a `main` al cerrar la sesión.
7. **Separación de documentos:**
   - `docs/PLAN_APRENDIZAJE.md`: hoja de ruta y checklist de avance.
   - `docs/ANOTACIONES.md`: únicamente dudas o temas postergados para revisar más adelante.
   - `AGENTS.md`: reglas activas de proceso y arquitectura para la IA.

## 2. Arquitectura y Estilo C++
8. **Organización y nombres por dominio dentro de `src/`:** Agrupar los módulos por función/dominio (ej. `src/semaforo/`) usando el prefijo del dominio en los archivos (`semaforo_estado.h`, `semaforo_comando.h`, etc.) y aislar los adaptadores físicos en `src/esp32/` (sin usar `lib/` ni `include/` salvo necesidad explícita).
9. **Arquitectura en capas (HAL + 3 etapas):**
   - Mantener la **lógica de dominio** y los **controladores** en C++ puro, sin `#include <Arduino.h>` ni llamadas directas a pines, reloj (`millis`) o `Serial`, y libres de detalles físicos (ej. debounce separado de la lógica de negocio).
   - Abstraer el hardware mediante interfaces HAL (`*_hardware.h`) y estructurar los controladores con un ciclo explícito de 3 etapas: **Leer → Actualizar → Aplicar**.
   - **Ejecución no bloqueante:** ningún `tick()` ni `loop()` debe usar `delay()` ni bucles `while` de espera, para no bloquear periféricos ni tareas FreeRTOS (especialmente crítico en micros de 1 núcleo como el ESP32-C3).
10. **Estilo C++ compacto:** Usar `#pragma once` en los headers, formato *header-only* para adaptadores simples/mocks, *early returns* / *guards* en una sola línea evitando `if` anidados innecesarios, y evitar asignaciones dinámicas (`std::string`) en el dominio cuando basten C-strings simples.
11. **Mutaciones explícitas y `enum class`:**
    - Evitar llamadas con efectos secundarios (que cambian estado) dentro de condiciones `if` (especialmente combinadas con `&&` o `||`); ejecutarlas antes o dentro del bloque `{ ... }`, o documentar explícitamente por qué si hiciera falta.
    - Preferir siempre `enum class` sobre `enum` clásico y despacharlos con `switch` cubriendo todos sus casos.

## 3. Pirámide de Testing
11. **Tres niveles de verificación:**
   - **Unitario (`pio test -e native`):** lógica de dominio pura en PC, sin placa.
   - **Integración con Mocks (`pio test -e native`):** controlador + `*Mock` en memoria, en subcarpetas bajo `test/` (ej. `test/test_controlador/`).
   - **E2E (`wokwi-cli --scenario test/e2e/...`):** validar el firmware real contra `diagram.json` al cerrar hitos funcionales (cuidando la cuota mensual de Wokwi CI).

## 4. Diagramas Wokwi (`diagram.json`)
12. **Ruteo limpio y sin cruces:**
   - Ubicar el bus común (`GND`) por el perímetro exterior (por encima de los componentes y por el lateral izquierdo) para no cruzar cables de señal.
   - Si un pin está del lado opuesto de la placa, rodearla por fuera (nunca atravesar el chip) en carriles paralelos separados `~10–15 px`, dejando como carril interno el recorrido más corto y como externo el más largo.
13. **Control exacto del último giro en Wokwi:**
   - Wokwi ajusta automáticamente la longitud del **último** segmento al pin destino. Para fijar la coordenada de un giro antes de entrar al pin (y evitar superposiciones con otros cables o patas), incluir el segmento perpendicular previo (ej. `["h15", "v70", "h-160", "v-138"]` en lugar de terminar en `"h-160"`).
14. **Validación:** Ejecutar `wokwi-cli lint boards/<variante>` tras cada cambio en `diagram.json`.
