/*
  rede.h - conexao Wi-Fi e portal de configuracao (biblioteca PortalWiFi)

  Esconde os detalhes da PortalWiFi do resto do programa: quem usa
  este modulo so precisa saber conectar, desligar e abrir o portal.
*/
#pragma once

#include <PortalWiFi.h>
#include <functional>

namespace rede {

  void iniciar();                      // aplica os ajustes do config.h e le as credenciais
  bool precisaConfigurar();            // sem credenciais, ou o portal foi pedido
  void executarPortal(std::function<void()> aoMudar);  // NAO retorna (reinicia a placa)

  bool conectar();                     // conecta com as credenciais salvas
  void desligar();                     // desliga o Wi-Fi e libera a memoria

  bool verificarPedido();              // chamar no loop(); true enquanto o botao esta apertado
  bool temCredenciais();
  const String &hostname();
  const PortalWiFi &portal();          // consultas (estado do portal, rede salva...)

}
