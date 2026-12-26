#pragma once

#include "semaforo_estado.h"
#include <cstdint>

// Comandos estrictos soportados (case-sensitive):
// - "NEXT"                    : avanza al siguiente estado
// - "SET:ROJO"                : fija el estado en ROJO
// - "SET:AMARILLO"            : fija el estado en AMARILLO
// - "SET:VERDE"               : fija el estado en VERDE
// - "SET:NOCTURNO"            : activa modo nocturno (amarillo intermitente)
// - "AUTO:1"                  : activa el modo automático
// - "AUTO:0"                  : desactiva el modo automático
// - "TIEMPOS:<r>,<a>,<v>"     : configura duraciones en ms (enteros > 0)
// - "BRILLO:<0..100>"         : ajusta brillo PWM en porcentaje
// - "HELP" o "?"              : muestra la lista de comandos disponibles

enum class TipoComando {
  INVALIDO = 0,
  SIGUIENTE,
  FIJAR_ESTADO,
  MODO_AUTO,
  CONFIGURAR_TIEMPOS,
  CONFIGURAR_BRILLO,
  AYUDA
};

inline constexpr const char *TEXTO_AYUDA_COMANDOS =
    "Comandos:\n"
    "  NEXT - Siguiente estado\n"
    "  SET:ROJO|AMARILLO|VERDE|NOCTURNO - Fija estado\n"
    "  AUTO:1|0 - Modo auto\n"
    "  TIEMPOS:<r>,<a>,<v> - Duraciones ms (>0)\n"
    "  BRILLO:<0..100> - Brillo PWM (%)\n"
    "  WIFI:<ssid>,<pass> - Configura WiFi\n"
    "  MQTT:<host>,<p>,<u>,<k>|CLEAR - Configura MQTT\n"
    "  WEB:<user>,<pass>|CLEAR - Auth Web local\n"
    "  STATUS|AP - Diagnostico / modo AP (Serial)\n"
    "  HELP|? - Ayuda";

inline constexpr const char *TEXTO_ERROR_COMANDO =
    "ERROR: comando invalido. Envie HELP o ?";

inline constexpr const char *TEXTO_BIENVENIDA_CANAL =
    "Envie HELP o ? para ver comandos";

struct ComandoSemaforo {
  TipoComando tipo = TipoComando::INVALIDO;
  EstadoSemaforo estado = EstadoSemaforo::ROJO;
  bool modoAuto = false;
  unsigned long tiempoRojoMs = 0;
  unsigned long tiempoAmarilloMs = 0;
  unsigned long tiempoVerdeMs = 0;
  uint8_t brilloPct = 100;
};

ComandoSemaforo parsearComando(const char *texto);
