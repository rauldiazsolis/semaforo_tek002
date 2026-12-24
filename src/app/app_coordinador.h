#pragma once
#ifndef APP_COORDINADOR_H
#define APP_COORDINADOR_H

#include "semaforo/semaforo_canal.h"
#include "semaforo/semaforo_comando.h"
#include "semaforo/semaforo_config.h"
#include "semaforo/semaforo_controlador.h"

class AppCoordinador {
private:
  SemaforoControlador &semaforo;
  ICanalComandos *canal;
  IAlmacenConfig *almacen;
  ConfigSemaforo configActual;

  void guardarConfig() {
    if (almacen == nullptr) return;
    almacen->cargar(configActual);
    semaforo.exportarConfiguracion(configActual);
    almacen->guardar(configActual);
  }

  void notificar() {
    if (canal == nullptr) return;
    canal->notificarEstado(semaforo.obtenerEstado(), semaforo.esModoAuto());
  }

public:
  AppCoordinador(SemaforoControlador &controladorSemaforo,
                 ICanalComandos *canalComandos = nullptr,
                 IAlmacenConfig *almacenConfig = nullptr)
      : semaforo(controladorSemaforo), canal(canalComandos),
        almacen(almacenConfig) {}

  void iniciar() {
    if (almacen != nullptr) {
      almacen->cargar(configActual);
      semaforo.aplicarConfiguracion(configActual);
    }
    semaforo.iniciar();
    notificar();
  }

  void tick() {
    char cmdBuffer[48] = {0};
    bool hayCmdExterno = false;
    if (canal != nullptr) {
      hayCmdExterno = canal->leerComando(cmdBuffer, sizeof(cmdBuffer));
    }

    bool modoAutoAntes = semaforo.esModoAuto();
    bool huboCambioColor = false;
    bool huboAccionExplicita = false;

    if (hayCmdExterno) {
      ComandoSemaforo cmd = parsearComando(cmdBuffer);
      if (cmd.tipo == TipoComando::INVALIDO) {
        if (canal != nullptr) canal->notificarMensaje(TEXTO_ERROR_COMANDO);
      } else if (cmd.tipo == TipoComando::AYUDA) {
        if (canal != nullptr) canal->notificarMensaje(TEXTO_AYUDA_COMANDOS);
      } else {
        huboAccionExplicita = true;
        huboCambioColor = semaforo.ejecutarComando(cmd);
      }
    }

    if (!huboCambioColor) {
      huboCambioColor = semaforo.tick();
    }

    if (huboAccionExplicita) {
      guardarConfig();
    }

    if (huboCambioColor || modoAutoAntes != semaforo.esModoAuto()) {
      notificar();
    }
  }
};

#endif

