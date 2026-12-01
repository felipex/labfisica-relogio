/*
  PortalWiFi - portal de configuracao Wi-Fi para ESP32
  ====================================================
  - Rede domestica (WPA2 com uma senha) ou corporativa/eduroam
    (WPA2-Enterprise, com usuario e senha)
  - Credenciais gravadas na flash (NVS), nunca no codigo-fonte
  - Portal web em rede propria protegida por senha, com pagina que
    abre sozinha no celular (captive portal) e endereco <host>.local
  - Testa a conexao antes de salvar
  - Abre o portal: sem credenciais, segurando um botao, ou com o
    comando "config" no Serial Monitor
  - Nao depende de nenhuma tela: avisa o seu programa quando o estado
    muda (aoMudarEstado), e voce mostra como quiser

  Requer: core ESP32 2.0.x (testado para 2.0.17)

  ATENCAO: a senha fica gravada na flash em texto puro. Quem tiver a
  placa em maos consegue le-la.
*/
#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <functional>

class WebServer;
class DNSServer;

enum class TipoRede : uint8_t {
  Pessoal    = 0,   // WPA2-Personal: nome da rede + senha
  Enterprise = 1,   // WPA2-Enterprise (eduroam): nome da rede + usuario + senha
};

enum class EstadoPortal : uint8_t {
  Aguardando,   // esperando o formulario
  Testando,     // testando a conexao com os dados enviados
  Sucesso,      // salvou; a placa vai reiniciar
  Falha,        // o teste falhou ou faltou algum dado
};

struct ConfigWiFi {
  TipoRede tipo = TipoRede::Pessoal;
  String ssid;         // nome da rede
  String usuario;      // so Enterprise
  String senha;
  String identidade;   // so Enterprise; vazio = usa o usuario
  String hostname;
  bool temCredenciais() const;
};

class PortalWiFi {
public:
  // nomeProjeto: nome da "gaveta" na flash (ate 15 caracteres).
  // Projetos com o mesmo nome compartilham as credenciais salvas.
  explicit PortalWiFi(const char *nomeProjeto = "portalwifi");

  // ---------- Ajustes (chame ANTES de iniciar) ----------
  void definirHostnamePadrao(const char *hostname);        // ex.: "labfisica-999"
  void definirRedePadrao(const char *ssid, TipoRede tipo); // ex.: "eduroam", TipoRede::Enterprise
  void definirSenhaPortal(const char *senha);              // minimo 8 caracteres
  void definirBotao(int pino, unsigned long msSegurar = 3000); // -1 = sem botao
  void definirTempoLimitePortal(unsigned long ms);         // padrao: 5 min sem uso
  void definirCertificadoCA(const char *pem);              // opcional, so Enterprise
  void aoMudarEstado(std::function<void()> funcao);        // para mostrar o portal numa tela

  // ---------- Uso ----------
  void iniciar();                   // le a configuracao salva
  bool precisaConfigurar();         // true se nao ha credenciais ou o portal foi pedido
  void executarPortal();            // roda o portal; NAO retorna (reinicia a placa)
  bool conectar(unsigned long tempoLimiteMs = 30000);
  bool sincronizarHora(long fusoSegundos, unsigned long tempoLimiteMs = 15000);
  void desligarWiFi();              // desconecta e libera a memoria do Wi-Fi
  bool verificarPedido();           // chame no loop(); true enquanto o botao esta apertado
  void pedirPortalEReiniciar();     // reinicia direto no portal
  void apagarCredenciais();

  // ---------- Consultas ----------
  const ConfigWiFi &config() const       { return _cfg; }
  const String &hostname() const         { return _cfg.hostname; }
  const char *senhaPortal() const        { return _senhaPortal.c_str(); }
  const char *enderecoPortal() const     { return "192.168.4.1"; }
  EstadoPortal estado() const            { return _estado; }
  const char *textoEstado() const;
  const String &detalhe() const          { return _detalhe; }
  static int ultimoMotivo()              { return _motivo; }
  static const char *explicarMotivo(int motivo);
  static String normalizarHostname(String h, const char *padrao);

private:
  void carregar();
  void salvar(const ConfigWiFi &c);
  void iniciarConexao(const ConfigWiFi &c);
  void escanearRedes();
  void verificarTeste();
  void notificar();
  void mudarEstado(EstadoPortal e, const String &detalhe);

  void enviarPagina(const String &corpo, int atualizarEmSeg = 0);
  String caixaEstado();
  void paginaRaiz();
  void paginaStatus();
  void paginaSalvar();
  void paginaApagar();
  void paginaSair();

  static void eventoWiFi(WiFiEvent_t evento, WiFiEventInfo_t info);
  static volatile int _motivo;
  static bool _eventoRegistrado;

  String _nomeProjeto;
  String _hostnamePadrao = "esp32-portal";
  String _ssidPadrao;
  TipoRede _tipoPadrao = TipoRede::Pessoal;
  String _senhaPortal = "configurar";
  int _pinoBotao = 0;
  unsigned long _msSegurar = 3000;
  unsigned long _tempoLimitePortal = 5UL * 60 * 1000;
  const char *_certificadoCA = nullptr;
  std::function<void()> _aoMudar;

  ConfigWiFi _cfg;
  ConfigWiFi _cfgNova;
  EstadoPortal _estado = EstadoPortal::Aguardando;
  String _detalhe;
  String _opcoesRedes;     // <option> do HTML com as redes encontradas
  String _redesEnterprise; // lista JS das redes Enterprise encontradas

  WebServer *_servidor = nullptr;
  DNSServer *_dns = nullptr;
  unsigned long _inicioTeste = 0;
  unsigned long _ultimoAcesso = 0;
  unsigned long _reiniciarEm = 0;
  unsigned long _pressionadoDesde = 0;
};
