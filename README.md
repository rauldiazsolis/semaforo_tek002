# Semáforo ESP32 (`semaforo_tek002`)

Proyecto de aprendizaje sobre **ESP32 + PlatformIO + Wokwi**, enfocado en arquitectura desacoplada y pruebas en múltiples niveles (unitarias, integración con mocks y E2E en simulador).

## Estructura del Proyecto

- `src/main.cpp`: Punto de entrada del firmware Arduino/ESP32.
- `src/semaforo/`: Dominio del semáforo en C++ puro (lógica, contrato HAL `IHardwareSemaforo` y controlador de 3 etapas).
- `src/esp32/`: Adaptador físico para la placa (`HardwareESP32`).
- `test/`: Pruebas automatizadas con Unity.
- `diagram.json` y `wokwi.toml`: Definición del circuito virtual y configuración del simulador Wokwi.
- `test/e2e/test_circuito.yaml`: Escenario E2E automatizado para Wokwi.
- `docs/PLAN_APRENDIZAJE.md`: Hoja de ruta y checklist de avance por sesiones.

## Conexiones (ESP32 NodeMCU-32S)

| Componente | Pin ESP32 | Notas |
| :--- | :--- | :--- |
| LED Rojo | `25` | Resistencia 220 Ω a GND |
| LED Amarillo | `26` | Resistencia 220 Ω a GND |
| LED Verde | `27` | Resistencia 220 Ω a GND |
| Botón | `14` | Configurado como `INPUT_PULLUP` (activo en `LOW`) |

## Comandos Principales

```powershell
# Compilar el firmware para ESP32
pio run

# Subir firmware a la placa conectada por USB
pio run -t upload

# Ejecutar tests unitarios en PC (sin placa, entorno [env:native])
pio test -e native

# Ejecutar tests en la placa ESP32 conectada por USB (entorno [env:nodemcu-32s])
pio test -e nodemcu-32s

# Ejecutar test E2E del circuito en Wokwi (requiere WOKWI_CLI_TOKEN)
wokwi-cli --scenario test/e2e/test_circuito.yaml --timeout 15000 .
```

## Seguimiento

Consulta el progreso completo y las próximas tareas en [docs/PLAN_APRENDIZAJE.md](docs/PLAN_APRENDIZAJE.md).

