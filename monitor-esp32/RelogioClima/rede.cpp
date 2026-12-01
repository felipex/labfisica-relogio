#include "rede.h"
#include "config.h"

namespace {
  PortalWiFi portalWiFi(NOME_PROJETO);
}

namespace rede {

void iniciar()
{
  portalWiFi.definirHostnamePadrao(HOSTNAME_PADRAO);
  portalWiFi.definirRedePadrao(REDE_PADRAO, TipoRede::Enterprise);
  portalWiFi.definirSenhaPortal(SENHA_PORTAL);
  portalWiFi.definirBotao(PINO_BOTAO_CONFIG, TEMPO_BOTAO_CONFIG_MS);
  portalWiFi.iniciar();
}

bool precisaConfigurar()
{
  return portalWiFi.precisaConfigurar();
}

void executarPortal(std::function<void()> aoMudar)
{
  portalWiFi.aoMudarEstado(aoMudar);
  portalWiFi.executarPortal();
}

bool conectar()
{
  return portalWiFi.conectar();
}

void desligar()
{
  portalWiFi.desligarWiFi();
}

bool verificarPedido()
{
  return portalWiFi.verificarPedido();
}

bool temCredenciais()
{
  return portalWiFi.config().temCredenciais();
}

const String &hostname()
{
  return portalWiFi.hostname();
}

const PortalWiFi &portal()
{
  return portalWiFi;
}

}  // namespace rede
