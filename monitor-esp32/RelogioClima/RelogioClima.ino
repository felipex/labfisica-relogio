/*
  RelogioClima - relogio com temperatura e umidade em monitor VGA
  ================================================================
  Placa: ESP32 Dev Module (core ESP32 2.0.17)

  As medidas chegam de um controlador (Uno, ESP, STM32...) pela serial,
  no Protocolo LAB v1 (PROTOCOLO.md, na raiz do repositorio). Este ESP32
  so escuta: mostra na tela o que chega, sem saber qual placa esta do
  outro lado.

  Bibliotecas necessarias:
    - FabGL 1.0.9
    - PortalWiFi e ProtocoloLab (pasta libraries/ do repositorio)

  Arquivos do projeto (cada um aparece como uma aba na IDE):
    RelogioClima.ino   este arquivo: so liga as partes entre si
    config.h           TODOS os ajustes: rede, fuso, pinos, tempos...
    receptor.h/.cpp    recebe e confere as mensagens do controlador
    rede.h/.cpp        Wi-Fi e portal de configuracao
    hora.h/.cpp        NTP, hora da compilacao, reinicio diario
    tela.h/.cpp        tudo o que aparece no monitor
    display7seg.h/.cpp desenho dos digitos de 7 segmentos

  LIGACOES (pinos no config.h)
    Controlador: TX dele -> GPIO34, e GND comum.
                 Se for de 5 V (Uno): divisor 1k/2k no fio (veja o README).
    Botao CONFIG: entre o GPIO14 e o GND, sem resistor.
                  Segure 1 s com o relogio rodando, ou digite "config"
                  no Serial Monitor (115200).
*/

#include "config.h"
#include "rede.h"
#include "hora.h"
#include "tela.h"
#include "receptor.h"

// Traduz o estado do portal (modulo rede) para o que a tela mostra
InfoPortal informacoesDoPortal()
{
  const PortalWiFi &p = rede::portal();
  const ConfigWiFi &c = p.config();

  InfoPortal info;
  info.rede     = p.hostname();
  info.senha    = p.senhaPortal();
  info.endereco = String("http://") + p.enderecoPortal();
  info.mdns     = "http://" + p.hostname() + ".local";
  info.situacao = p.textoEstado();
  info.detalhe  = p.detalhe();
  info.salvo    = c.temCredenciais() ? "Salvo: " + c.ssid + " / " + c.usuario
                                     : String("Nenhuma rede salva");
  switch (p.estado()) {
    case EstadoPortal::Testando: info.cor = InfoPortal::Atencao; break;
    case EstadoPortal::Sucesso:  info.cor = InfoPortal::Ok;      break;
    case EstadoPortal::Falha:    info.cor = InfoPortal::Erro;    break;
    default:                     info.cor = InfoPortal::Normal;  break;
  }
  return info;
}

// Texto do canto direito da barra de titulo
String textoDeStatus()
{
  if (hora::daRede()) {
    return rede::hostname() + " | sinc. " + hora::textoSincronizacao();
  }
  return String("SEM REDE: aperte o botao CONFIG");
}

// Atualiza o nome e os paineis com os dados do controlador
void mostrarControlador()
{
  receptor::Dados d;
  receptor::obter(d);
  tela::mostrarNo(d.recebeu ? d.nome : "controlador", 0, 0);
  tela::mostrarClima(d.temperatura, d.umidade, receptor::aviso(d));
}

void setup()
{
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== RelogioClima ===");
  Serial.println("Digite 'config' para abrir o portal de configuracao.");

  // 1. Rede: se faltar configuracao, abre o portal (nao retorna)
  rede::iniciar();
  if (rede::precisaConfigurar()) {
    tela::iniciarModoPortal();
    rede::executarPortal([]() { tela::desenharPortal(informacoesDoPortal()); });
  }

  // 2. Hora: conecta, acerta e DESLIGA o Wi-Fi antes de ligar o VGA,
  //    para os dois nunca disputarem a memoria
  bool conectou = rede::conectar();
  hora::iniciar(conectou);
  rede::desligar();

  // 3. Tela e receptor
  tela::iniciar();
  tela::mostrarStatus(textoDeStatus().c_str(), hora::daRede());
  receptor::iniciar();
}

void loop()
{
  // --- Relogio ---
  if (hora::atualizar()) {
    tela::mostrarHora(hora::agora());
  }

  // --- Controlador: redesenha quando os dados mudam ---
  static uint32_t versaoMostrada = 0;
  uint32_t v = receptor::versao();
  if (v != versaoMostrada) {
    versaoMostrada = v;
    mostrarControlador();
  }

  // --- Botao CONFIG segurado ou "config" no Serial -> portal ---
  tela::mostrarAvisoBotao(rede::verificarPedido());

  vTaskDelay(pdMS_TO_TICKS(20));
}
