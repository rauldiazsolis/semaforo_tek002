# Reglas de Trabajo y Aprendizaje (`AGENTS.md`)

1. **Continuidad mínima entre sesiones:** Al iniciar una sesión, leer `docs/PLAN_APRENDIZAJE.md` para retomar exactamente desde el último punto pendiente sin necesidad de reexplicar el contexto.
2. **Revisión antes de cerrar etapas:** No asumir ni marcar una etapa o sesión como completada (`[x]`) hasta revisarla juntos y recibir confirmación explícita del usuario.
3. **Consistencia del repositorio:** Antes de cerrar cada paso, verificar que el firmware compila (`pio run`), que los tests pasan (`pio test -e native`) y que `docs/PLAN_APRENDIZAJE.md` refleja el estado real.
4. **Separación de documentos:**
   - `docs/PLAN_APRENDIZAJE.md`: hoja de ruta y checklist de avance.
   - `docs/ANOTACIONES.md`: únicamente dudas o temas postergados para revisar más adelante.
   - `AGENTS.md`: reglas activas de proceso y arquitectura para la IA.
5. **Estilo C++ del proyecto:** Usar `#pragma once` en los headers y formato *header-only* (sin `.cpp` separado) para adaptadores simples como implementaciones HAL o mocks.

