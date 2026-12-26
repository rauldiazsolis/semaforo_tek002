# Semáforo ESP32 (`semaforo_tek002`)

Proyecto de aprendizaje sobre **ESP32 + PlatformIO + Wokwi**, enfocado en arquitectura desacoplada y pruebas en múltiples niveles (unitarias, integración con mocks y E2E en simulador).

## Estructura del Proyecto

- `src/main.cpp`: Punto de entrada del firmware Arduino/ESP32.
- `src/semaforo/`: Dominio del semáforo en C++ puro (lógica, contrato HAL `IHardwareSemaforo` y controlador de 3 etapas).
- `src/esp32/`: Adaptador físico para la placa (`HardwareESP32`).
- `test/`: Pruebas automatizadas con Unity.
- `boards/`: Variantes de hardware (`nodemcu-32s` y `esp32-c3-supermini`), cada una con su `pines.h`, `diagram.json` y `wokwi.toml`.
- `test/e2e/`: Escenarios E2E automatizados para Wokwi (`test_circuito_nodemcu32s.yaml` y `test_circuito_c3.yaml`).
- `docs/PLAN_APRENDIZAJE.md`: Hoja de ruta y checklist de avance por sesiones.

## Conexiones por Variante

### NodeMCU-32S (`boards/nodemcu-32s/pines.h`)

| Componente | Pin ESP32 | Notas |
| :--- | :--- | :--- |
| LED Rojo | `25` | Resistencia 220 Ω a GND |
| LED Amarillo | `26` | Resistencia 220 Ω a GND |
| LED Verde | `27` | Resistencia 220 Ω a GND |
| Botón | `14` | Configurado como `INPUT_PULLUP` (activo en `LOW`) |

### ESP32-C3 SuperMini (`boards/esp32-c3-supermini/pines.h`)

| Componente | Pin ESP32-C3 | Notas |
| :--- | :--- | :--- |
| LED Rojo | `3` | Resistencia 220 Ω a GND |
| LED Amarillo | `4` | Resistencia 220 Ω a GND |
| LED Verde | `5` | Resistencia 220 Ω a GND |
| Botón | `6` | Configurado como `INPUT_PULLUP` (activo en `LOW`) |

## Comandos Principales

```powershell
# Compilar el firmware (por defecto nodemcu-32s, o especificar variante)
pio run -e nodemcu-32s
pio run -e esp32-c3-supermini

# Actualizar compile_commands.json para clangd según el entorno activo
pio run -t compiledb -e nodemcu-32s

# Subir firmware a la placa conectada por USB
pio run -e nodemcu-32s -t upload
pio run -e esp32-c3-supermini -t upload

# Ejecutar tests unitarios e integración en PC (sin placa, entorno [env:native])
pio test -e native

# Ejecutar tests E2E en Wokwi (requiere WOKWI_CLI_TOKEN)
wokwi-cli boards/nodemcu-32s --scenario ../../test/e2e/test_circuito_nodemcu32s.yaml --timeout 15000
pio run -e esp32-c3-supermini-wokwi; wokwi-cli boards/esp32-c3-supermini --scenario ../../test/e2e/test_circuito_c3.yaml --timeout 15000
```

## Cómo Agregar una Nueva Variante de Hardware

Para sumar otra placa manteniendo exactamente el mismo código en `src/`:

1. **Crear la carpeta de la placa** en `boards/<nueva-variante>/` con:
   - `pines.h`: definir `PIN_ROJO`, `PIN_AMARILLO`, `PIN_VERDE` y `PIN_BOTON`.
   - `diagram.json`: circuito virtual Wokwi con la placa y los pines elegidos.
   - `wokwi.toml`: apuntando a `../../.pio/build/<entorno-wokwi>/firmware.bin` y `.elf`.
2. **Registrar el entorno en `platformio.ini`:**
   - Definir `[env:<nueva-variante>]` con `board`, `build_flags = -Iboards/<nueva-variante>` (y flags USB-CDC si la placa usa USB nativo) y `extra_scripts = post:scripts/update_compiledb.py`.
   - Si la placa usa USB-CDC en físico pero Wokwi escucha `UART0`, agregar `[env:<nueva-variante>-wokwi]` heredando con `extends = env:<nueva-variante>` y `-DARDUINO_USB_CDC_ON_BOOT=0`.
3. **Crear el escenario E2E** en `test/e2e/test_circuito_<nueva-variante>.yaml` validando los pines correspondientes.
4. **Verificar los 3 niveles:**
   - `pio test -e native` (unitarios + integración).
   - `pio run -e <nueva-variante>` (compilación y actualización automática de `compile_commands.json` para `clangd`).
   - `wokwi-cli boards/<nueva-variante> --scenario ../../test/e2e/test_circuito_<nueva-variante>.yaml --timeout 15000`.

## Matriz de Comandos y Permisos por Canal

Los comandos sensibles (credenciales de red y actualización de firmware) **no** se aceptan por canales remotos sin autenticación ni por `/api/comando`:

| Comando / Acción | Botón físico | Serial (USB) | BLE\* | Web local | MQTT (TLS) |
| :--- | :---: | :---: | :---: | :---: | :---: |
| `NEXT` | Click simple | ✅ | ✅ | ✅ | ✅ |
| `SET:ROJO\|AMARILLO\|VERDE\|NOCTURNO` | — | ✅ | ✅ | ✅ | ✅ |
| `AUTO:1` / `AUTO:0` | Doble click | ✅ | ✅ | ✅ | ✅ |
| `TIEMPOS:<r>,<a>,<v>` | — | ✅ | ✅ | ✅ (`/api/config`) | ✅ |
| `BRILLO:<0..100>` | — | ✅ | ✅ | — | ✅ |
| `HELP` / `?` | — | ✅ | ✅ | — | ✅ |
| Alternar modo AP (`Semaforo-XXXX`) | Long click | ✅ (`AP`) | — | — | — |
| `WIFI:<ssid>,<pass>` | — | ✅ | ✅ | ✅ (`/api/config`) | ❌ |
| `MQTT:<host>,<p>,<u>,<k>` / `MQTT:CLEAR` | — | ✅ | ✅ | ❌ | ❌ |
| `WEB:<user>,<pass>` / `WEB:CLEAR` | — | ✅ | ✅ | ❌ | ❌ |
| Actualización OTA (`ArduinoOTA :3232`) | — | — | — | ❌ (solo LAN) | ❌ |
| `STATUS` (diagnóstico sin claves) | — | ✅ | — | — | — |

> \* BLE está desactivado por defecto en ambas variantes (`-DUSAR_BLE=0`) para reservar heap contiguo suficiente para el handshake TLS de MQTT.
> La Web local (`/`, `/api/estado`, `/api/comando` y `/api/config`) usa HTTP Basic Auth en modo STA cuando se configura `WEB:<user>,<pass>` en NVS (`MODO_AP` y SSE `:81` quedan abiertos para compatibilidad con Captive Portal y `EventSource`).

## Seguimiento

Consulta el progreso completo y las próximas tareas en [docs/PLAN_APRENDIZAJE.md](docs/PLAN_APRENDIZAJE.md).

