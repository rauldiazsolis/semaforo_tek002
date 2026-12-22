# Anotaciones y Temas para Revisar Después

Lista de dudas, observaciones e ideas que surgen durante el aprendizaje para profundizar más adelante.

---

## PlatformIO y el IDE
- [ ] **Barra de tareas de PlatformIO (barra inferior):** Entender cómo manejar y configurar los botones/tasks de PlatformIO (Build `✓`, Upload `→`, Clean, Test `🧪`, Monitor serie, selector de entorno `Default (semaforo_tek002)` y puerto `Auto`), especialmente por qué el botón Test falló al estar seleccionado el entorno por defecto (`nodemcu-32s` en lugar de `native`).
- [ ] **Gestión de puertos serie (`Auto` vs. selección manual):** Revisar cómo decide PlatformIO el puerto (`Auto`, selector de la barra inferior, flags `--upload-port`/`--test-port` y opciones en `platformio.ini` como filtros por VID:PID) cuando conviven puertos virtuales (Bluetooth) con el adaptador USB del ESP32, y cómo evitar conflictos por puerto ocupado con el Serial Monitor.

---

## Arquitectura y Refactors Pendientes
- [x] **Mover `boton_debounce.h` fuera de `src/semaforo/`:** Movido a `src/entrada/boton.h` con soporte de `LONG_CLICK` (queda pendiente en el futuro evaluar soporte para múltiples botones/array).
- [ ] **Particiones Flash al combinar BLE + WiFi (`nodemcu-32s`):** Con solo BLE ya usa ~85.5% de Flash de la partición `default` (1.3 MB); al incluir `<WiFi.h>` en `main.cpp` probablemente convenga pasar a `board_build.partitions = min_spiffs.csv` en `platformio.ini`.
- [x] **Canal multiplexor (`canal_multiplexor.h`):** Combinar múltiples `ICanalComandos` (ej. `CanalBLE` + `CanalWeb` + `CanalMQTT`) bajo una sola interfaz para que `SemaforoControlador` no necesite cambios al sumar canales.
- [ ] **Autenticación en la Web Local:** Evaluar proteger `/api/comando` y `/api/config` con usuario/clave HTTP o token cuando la web salga de pruebas locales.

