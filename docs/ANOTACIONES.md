# Anotaciones y Temas para Revisar Después

Lista de dudas, observaciones e ideas que surgen durante el aprendizaje para profundizar más adelante.

---

## PlatformIO y el IDE
- [ ] **Barra de tareas de PlatformIO (barra inferior):** Entender cómo manejar y configurar los botones/tasks de PlatformIO (Build `✓`, Upload `→`, Clean, Test `🧪`, Monitor serie, selector de entorno `Default (semaforo_tek002)` y puerto `Auto`), especialmente por qué el botón Test falló al estar seleccionado el entorno por defecto (`nodemcu-32s` en lugar de `native`).
- [ ] **Gestión de puertos serie (`Auto` vs. selección manual):** Revisar cómo decide PlatformIO el puerto (`Auto`, selector de la barra inferior, flags `--upload-port`/`--test-port` y opciones en `platformio.ini` como filtros por VID:PID) cuando conviven puertos virtuales (Bluetooth) con el adaptador USB del ESP32, y cómo evitar conflictos por puerto ocupado con el Serial Monitor.

---

## Arquitectura y Refactors Pendientes
- [ ] **Mover `boton_debounce.h` fuera de `src/semaforo/`:** Hoy el módulo de botón no es específico del semáforo y el nombre `debounce` quedó chico; evaluar moverlo a un dominio propio (ej. `src/entrada/boton.h`), sumar soporte para múltiples botones (array/instancias) y `long-click` (para forzar modo configuración AP).
- [ ] **Regla en `AGENTS.md` sobre `tick()` no bloqueante:** Documentar explícitamente que ningún `tick()` debe usar `delay()` ni `while` de espera.

