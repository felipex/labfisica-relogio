#include "PortalWiFi.h"
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include "esp_wpa2.h"
#include "time.h"

volatile int PortalWiFi::_motivo = -1;
bool PortalWiFi::_eventoRegistrado = false;

// =================================================================
// Auxiliares
// =================================================================
bool ConfigWiFi::temCredenciais() const
{
  if (ssid.length() == 0) return false;
  if (tipo == TipoRede::Enterprise) return usuario.length() > 0 && senha.length() > 0;
  return true;   // rede pessoal pode ser aberta (sem senha)
}

// Escapa texto para dentro do HTML
static String html(const String &s)
{
  String r;
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s[i];
    if      (c == '&')  r += "&amp;";
    else if (c == '<')  r += "&lt;";
    else if (c == '>')  r += "&gt;";
    else if (c == '"')  r += "&quot;";
    else if (c == '\'') r += "&#39;";
    else                r += c;
  }
  return r;
}

// Escapa texto para dentro de uma string JavaScript entre aspas duplas
static String js(const String &s)
{
  String r;
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s[i];
    if      (c == '\\') r += "\\\\";
    else if (c == '"')  r += "\\\"";
    else if (c == '<')  r += "\\x3c";
    else if (c >= 0 && c < 32) continue;
    else                r += c;
  }
  return r;
}

String PortalWiFi::normalizarHostname(String h, const char *padrao)
{
  h.trim();
  h.toLowerCase();
  h.replace('_', '-');
  h.replace(' ', '-');
  String r;
  for (unsigned int i = 0; i < h.length(); i++) {
    char c = h[i];
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-') r += c;
  }
  while (r.startsWith("-")) r.remove(0, 1);
  while (r.endsWith("-"))   r.remove(r.length() - 1);
  if (r.length() > 32) r = r.substring(0, 32);
  if (r.length() == 0) r = padrao;
  return r;
}

const char *PortalWiFi::explicarMotivo(int motivo)
{
  switch (motivo) {
    case 2:   return "autenticacao expirou";
    case 15:  return "senha incorreta";
    case 23:  return "usuario/senha recusados (802.1X)";
    case 200: return "sinal fraco";
    case 201: return "rede nao encontrada";
    case 202: return "falha de autenticacao (dados errados?)";
    case 203: return "falha de associacao";
    case 204: return "servidor recusou as credenciais";
    case -1:  return "sem resposta da rede";
    default:  return "erro de conexao";
  }
}

void PortalWiFi::eventoWiFi(WiFiEvent_t evento, WiFiEventInfo_t info)
{
  if (evento == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    _motivo = info.wifi_sta_disconnected.reason;
  }
}

// =================================================================
// Ajustes
// =================================================================
PortalWiFi::PortalWiFi(const char *nomeProjeto) : _nomeProjeto(nomeProjeto)
{
  if (_nomeProjeto.length() > 15) _nomeProjeto = _nomeProjeto.substring(0, 15);
}

void PortalWiFi::definirHostnamePadrao(const char *hostname)
{
  _hostnamePadrao = normalizarHostname(hostname, "esp32-portal");
}

void PortalWiFi::definirRedePadrao(const char *ssid, TipoRede tipo)
{
  _ssidPadrao = ssid;
  _tipoPadrao = tipo;
}

void PortalWiFi::definirSenhaPortal(const char *senha)       { _senhaPortal = senha; }
void PortalWiFi::definirBotao(int pino, unsigned long ms)     { _pinoBotao = pino; _msSegurar = ms; }
void PortalWiFi::definirTempoLimitePortal(unsigned long ms)   { _tempoLimitePortal = ms; }
void PortalWiFi::definirCertificadoCA(const char *pem)        { _certificadoCA = pem; }
void PortalWiFi::aoMudarEstado(std::function<void()> funcao)  { _aoMudar = funcao; }

// =================================================================
// Memoria flash (NVS)
// =================================================================
void PortalWiFi::carregar()
{
  Preferences p;
  p.begin(_nomeProjeto.c_str(), true);
  _cfg.tipo       = (TipoRede)p.getUChar("tipo", (uint8_t)_tipoPadrao);
  _cfg.ssid       = p.getString("ssid", _ssidPadrao);
  _cfg.usuario    = p.getString("usuario", "");
  _cfg.senha      = p.getString("senha", "");
  _cfg.identidade = p.getString("ident", "");
  _cfg.hostname   = p.getString("host", _hostnamePadrao);
  p.end();
}

void PortalWiFi::salvar(const ConfigWiFi &c)
{
  Preferences p;
  p.begin(_nomeProjeto.c_str(), false);
  p.putUChar("tipo", (uint8_t)c.tipo);
  p.putString("ssid", c.ssid);
  p.putString("usuario", c.usuario);
  p.putString("senha", c.senha);
  p.putString("ident", c.identidade);
  p.putString("host", c.hostname);
  p.end();
}

void PortalWiFi::apagarCredenciais()
{
  Preferences p;
  p.begin(_nomeProjeto.c_str(), false);
  p.remove("usuario");
  p.remove("senha");
  p.remove("ident");
  p.putString("ssid", "");   // string vazia (e nao remove) para nao voltar ao padrao
  p.end();
  carregar();
}

void PortalWiFi::pedirPortalEReiniciar()
{
  Preferences p;
  p.begin(_nomeProjeto.c_str(), false);
  p.putBool("portal", true);
  p.end();
  Serial.println("[PortalWiFi] Reiniciando em modo configuracao...");
  delay(200);
  ESP.restart();
}

// =================================================================
// Uso normal
// =================================================================
void PortalWiFi::iniciar()
{
  if (_pinoBotao >= 0) pinMode(_pinoBotao, INPUT_PULLUP);
  if (!_eventoRegistrado) {
    WiFi.onEvent(eventoWiFi);
    _eventoRegistrado = true;
  }
  carregar();
}

bool PortalWiFi::precisaConfigurar()
{
  // Le e limpa o pedido de portal (botao/serial)
  Preferences p;
  p.begin(_nomeProjeto.c_str(), false);
  bool pedido = p.getBool("portal", false);
  if (pedido) p.putBool("portal", false);
  p.end();
  return pedido || !_cfg.temCredenciais();
}

void PortalWiFi::iniciarConexao(const ConfigWiFi &c)
{
  _motivo = -1;
  if (c.tipo == TipoRede::Enterprise) {
    String ident = c.identidade.length() > 0 ? c.identidade : c.usuario;
    esp_wifi_sta_wpa2_ent_set_identity((uint8_t *)ident.c_str(), ident.length());
    esp_wifi_sta_wpa2_ent_set_username((uint8_t *)c.usuario.c_str(), c.usuario.length());
    esp_wifi_sta_wpa2_ent_set_password((uint8_t *)c.senha.c_str(), c.senha.length());
    if (_certificadoCA && strlen(_certificadoCA) > 0) {
      esp_wifi_sta_wpa2_ent_set_ca_cert((uint8_t *)_certificadoCA, strlen(_certificadoCA) + 1);
    }
    esp_wifi_sta_wpa2_ent_enable();
    WiFi.begin(c.ssid.c_str());
  } else {
    esp_wifi_sta_wpa2_ent_disable();
    WiFi.begin(c.ssid.c_str(), c.senha.length() > 0 ? c.senha.c_str() : nullptr);
  }
}

bool PortalWiFi::conectar(unsigned long tempoLimiteMs)
{
  if (!_cfg.temCredenciais()) {
    Serial.println("[PortalWiFi] Sem credenciais salvas.");
    return false;
  }

  WiFi.persistent(false);                   // nao duplica a senha na area do Wi-Fi
  WiFi.setHostname(_cfg.hostname.c_str());  // precisa vir antes do mode()
  WiFi.mode(WIFI_STA);
  iniciarConexao(_cfg);

  Serial.printf("[PortalWiFi] Conectando a \"%s\" como %s", _cfg.ssid.c_str(), _cfg.hostname.c_str());
  unsigned long inicio = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - inicio > tempoLimiteMs) {
      Serial.printf(" FALHOU: %s\n", explicarMotivo(_motivo));
      return false;
    }
    Serial.print(".");
    delay(500);
  }
  Serial.print(" OK, IP ");
  Serial.println(WiFi.localIP());

  if (MDNS.begin(_cfg.hostname.c_str())) {
    MDNS.addService("http", "tcp", 80);
  }
  return true;
}

bool PortalWiFi::sincronizarHora(long fusoSegundos, unsigned long tempoLimiteMs)
{
  if (WiFi.status() != WL_CONNECTED) return false;
  configTime(fusoSegundos, 0, "a.st1.ntp.br", "pool.ntp.org", "time.google.com");
  struct tm agora;
  if (!getLocalTime(&agora, tempoLimiteMs)) {
    Serial.println("[PortalWiFi] NTP sem resposta.");
    return false;
  }
  Serial.println(&agora, "[PortalWiFi] Hora sincronizada: %d/%m/%Y %H:%M:%S");
  return true;
}

void PortalWiFi::desligarWiFi()
{
  MDNS.end();
  esp_wifi_sta_wpa2_ent_disable();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  Serial.printf("[PortalWiFi] Wi-Fi desligado. Memoria livre: %u bytes\n", ESP.getFreeHeap());
}

bool PortalWiFi::verificarPedido()
{
  if (_pinoBotao >= 0) {
    if (digitalRead(_pinoBotao) == LOW) {
      if (_pressionadoDesde == 0) _pressionadoDesde = millis();
      if (millis() - _pressionadoDesde > _msSegurar) pedirPortalEReiniciar();
    } else {
      _pressionadoDesde = 0;
    }
  }

  if (Serial.available()) {
    String comando = Serial.readStringUntil('\n');
    comando.trim();
    if (comando == "config") pedirPortalEReiniciar();
  }
  return _pressionadoDesde != 0;
}

// =================================================================
// Portal
// =================================================================
const char *PortalWiFi::textoEstado() const
{
  switch (_estado) {
    case EstadoPortal::Testando: return "Testando a conexao...";
    case EstadoPortal::Sucesso:  return "OK! Configuracao salva. Reiniciando...";
    case EstadoPortal::Falha:    return "Falhou. Confira os dados.";
    default:                     return "Aguardando configuracao";
  }
}

void PortalWiFi::notificar()
{
  if (_aoMudar) _aoMudar();
}

void PortalWiFi::mudarEstado(EstadoPortal e, const String &detalhe)
{
  _estado = e;
  _detalhe = detalhe;
  Serial.printf("[PortalWiFi] %s %s\n", textoEstado(), _detalhe.c_str());
  notificar();
}

void PortalWiFi::escanearRedes()
{
  Serial.println("[PortalWiFi] Procurando redes...");
  int n = WiFi.scanNetworks();
  _opcoesRedes = "";
  _redesEnterprise = "";
  String vistas = "\n";   // para nao repetir a mesma rede (varios pontos de acesso)
  int listadas = 0;
  for (int i = 0; i < n && listadas < 20; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.length() == 0 || vistas.indexOf("\n" + ssid + "\n") >= 0) continue;
    vistas += ssid + "\n";
    listadas++;
    bool ent = WiFi.encryptionType(i) == WIFI_AUTH_WPA2_ENTERPRISE;
    _opcoesRedes += "<option value=\"" + html(ssid) + "\">" + String(WiFi.RSSI(i)) + " dBm" +
                    (ent ? " - usuario e senha" : "") + "</option>";
    if (ent) _redesEnterprise += "\"" + js(ssid) + "\",";
  }
  WiFi.scanDelete();
  Serial.printf("[PortalWiFi] %d redes encontradas\n", listadas);
}

static const char CSS[] PROGMEM = R"(
<meta name="viewport" content="width=device-width,initial-scale=1">
<style>
 body{font-family:sans-serif;max-width:430px;margin:20px auto;padding:0 14px;background:#f4f6fa;color:#222}
 h1{font-size:1.3em;color:#1a3d8f} label{display:block;margin-top:12px;font-weight:bold}
 input[type=text],input[type=password]{width:100%;padding:9px;box-sizing:border-box;border:1px solid #aab;border-radius:6px}
 .op{font-weight:normal;margin-top:6px} small{color:#666;font-weight:normal}
 .caixa{padding:10px;border-radius:6px;margin:12px 0}
 .ok{background:#d9f5dd} .erro{background:#fbdcdc} .info{background:#e3ebfa}
 button{margin-top:14px;width:100%;padding:11px;border:0;border-radius:6px;background:#1a3d8f;color:#fff;font-size:1em}
 .perigo{background:#a33} .neutro{background:#778}
</style>)";

void PortalWiFi::enviarPagina(const String &corpo, int atualizarEmSeg)
{
  String p = "<!DOCTYPE html><html><head><meta charset='utf-8'>";
  if (atualizarEmSeg > 0) {
    p += "<meta http-equiv='refresh' content='" + String(atualizarEmSeg) + ";url=/status'>";
  }
  p += "<title>" + html(_cfg.hostname) + "</title>";
  p += FPSTR(CSS);
  p += "</head><body><h1>" + html(_cfg.hostname) + "</h1>";
  p += corpo;
  p += "</body></html>";
  _servidor->send(200, "text/html; charset=utf-8", p);
}

String PortalWiFi::caixaEstado()
{
  const char *classe = _estado == EstadoPortal::Sucesso ? "ok" :
                       _estado == EstadoPortal::Falha   ? "erro" : "info";
  String s = "<div class='caixa " + String(classe) + "'>" + textoEstado();
  if (_detalhe.length() > 0) s += "<br><small>" + html(_detalhe) + "</small>";
  return s + "</div>";
}

void PortalWiFi::paginaRaiz()
{
  _ultimoAcesso = millis();
  if (_estado == EstadoPortal::Testando) {
    _servidor->sendHeader("Location", "/status");
    _servidor->send(302);
    return;
  }

  bool ent = _cfg.tipo == TipoRede::Enterprise;
  String c = caixaEstado();
  c += "<form method='POST' action='/salvar'>";

  c += "<label>Tipo de rede</label>";
  c += "<label class='op'><input type='radio' name='tipo' value='pessoal' id='tp' onchange='m()'" +
       String(ent ? "" : " checked") + "> Dom&eacute;stica <small>(s&oacute; senha)</small></label>";
  c += "<label class='op'><input type='radio' name='tipo' value='ent' id='te' onchange='m()'" +
       String(ent ? " checked" : "") + "> Corporativa / eduroam <small>(usu&aacute;rio e senha)</small></label>";

  c += "<label>Nome da rede</label><input type='text' name='ssid' id='ssid' list='redes' "
       "autocapitalize='none' oninput='s()' value='" + html(_cfg.ssid) + "'>";
  c += "<datalist id='redes'>" + _opcoesRedes + "</datalist>";

  c += "<div id='ent'>";
  c += "<label>Usu&aacute;rio</label><input type='text' name='usuario' autocapitalize='none' "
       "placeholder='nome@instituicao.edu.br' value='" + html(_cfg.usuario) + "'>";
  c += "<label>Identidade externa <small>(opcional)</small></label><input type='text' "
       "name='identidade' autocapitalize='none' placeholder='ex.: anonymous@instituicao.edu.br' value='" +
       html(_cfg.identidade) + "'>";
  c += "</div>";

  c += "<label>Senha</label><input type='password' name='senha' placeholder='" +
       String(_cfg.senha.length() > 0 ? "(vazio = manter a senha salva)" : "") + "'>";

  c += "<label>Nome do host</label><input type='text' name='hostname' autocapitalize='none' value='" +
       html(_cfg.hostname) + "'><small>letras, n&uacute;meros e h&iacute;fen</small>";

  c += "<label class='op'><input type='checkbox' name='semTestar'> Salvar sem testar "
       "<small>(para configurar longe da rede)</small></label>";
  c += "<button type='submit'>Testar e salvar</button></form>";

  c += "<form method='POST' action='/apagar' onsubmit=\"return confirm('Apagar as credenciais salvas?')\">"
       "<button class='perigo' type='submit'>Apagar credenciais</button></form>";
  c += "<form method='POST' action='/sair'><button class='neutro' type='submit'>Sair sem alterar</button></form>";

  c += "<script>var ENT=[" + _redesEnterprise + "];"
       "function m(){document.getElementById('ent').style.display="
       "document.getElementById('te').checked?'block':'none';}"
       "function s(){if(ENT.indexOf(document.getElementById('ssid').value)>=0)"
       "{document.getElementById('te').checked=true;m();}}m();</script>";
  enviarPagina(c);
}

void PortalWiFi::paginaStatus()
{
  _ultimoAcesso = millis();
  String c = caixaEstado();
  if (_estado == EstadoPortal::Testando) {
    c += "<p>Isso leva at&eacute; 30 segundos. Se o celular desconectar, entre de novo na rede <b>" +
         html(_cfg.hostname) + "</b>.</p>";
    enviarPagina(c, 3);
  } else {
    if (_estado != EstadoPortal::Sucesso) c += "<p><a href='/'>Voltar ao formul&aacute;rio</a></p>";
    enviarPagina(c);
  }
}

void PortalWiFi::paginaSalvar()
{
  _ultimoAcesso = millis();
  if (_estado == EstadoPortal::Testando || _estado == EstadoPortal::Sucesso) {
    paginaStatus();
    return;
  }

  ConfigWiFi n;
  n.tipo = _servidor->arg("tipo") == "ent" ? TipoRede::Enterprise : TipoRede::Pessoal;
  n.ssid = _servidor->arg("ssid");
  n.ssid.trim();
  if (n.tipo == TipoRede::Enterprise) {
    n.usuario = _servidor->arg("usuario");
    n.usuario.trim();
    n.identidade = _servidor->arg("identidade");
    n.identidade.trim();
  }
  n.hostname = normalizarHostname(_servidor->arg("hostname"), _hostnamePadrao.c_str());

  // Senha vazia na mesma rede/usuario = mantem a senha ja salva
  String senha = _servidor->arg("senha");
  bool mesmaConta = n.tipo == _cfg.tipo && n.ssid == _cfg.ssid && n.usuario == _cfg.usuario;
  n.senha = senha.length() > 0 ? senha : (mesmaConta ? _cfg.senha : String(""));

  if (!n.temCredenciais()) {
    mudarEstado(EstadoPortal::Falha, n.ssid.length() == 0 ? "Informe o nome da rede"
                                                          : "Preencha usuario e senha");
    paginaRaiz();
    return;
  }

  _cfgNova = n;

  if (_servidor->hasArg("semTestar")) {
    salvar(_cfgNova);
    _reiniciarEm = millis() + 5000;
    mudarEstado(EstadoPortal::Sucesso, "Salvo sem testar");
    paginaStatus();
    return;
  }

  _inicioTeste = millis();
  iniciarConexao(_cfgNova);
  mudarEstado(EstadoPortal::Testando, "Rede: " + _cfgNova.ssid);
  paginaStatus();
}

void PortalWiFi::paginaApagar()
{
  _ultimoAcesso = millis();
  apagarCredenciais();
  mudarEstado(EstadoPortal::Aguardando, "Credenciais apagadas");
  paginaRaiz();
}

void PortalWiFi::paginaSair()
{
  enviarPagina("<div class='caixa info'>Saindo do modo configura&ccedil;&atilde;o...</div>");
  _reiniciarEm = millis() + 2000;
}

void PortalWiFi::verificarTeste()
{
  if (_estado != EstadoPortal::Testando) return;

  if (WiFi.status() == WL_CONNECTED) {
    salvar(_cfgNova);
    String ip = WiFi.localIP().toString();
    WiFi.disconnect();                  // so a estacao; o portal continua no ar
    esp_wifi_sta_wpa2_ent_disable();
    _reiniciarEm = millis() + 8000;
    mudarEstado(EstadoPortal::Sucesso, "Conectou! IP " + ip);
  } else if (millis() - _inicioTeste > 30000) {
    WiFi.disconnect();
    esp_wifi_sta_wpa2_ent_disable();
    mudarEstado(EstadoPortal::Falha, explicarMotivo(_motivo));
  }
}

void PortalWiFi::executarPortal()
{
  Serial.println("[PortalWiFi] === MODO CONFIGURACAO ===");
  _estado = EstadoPortal::Aguardando;
  _detalhe = "";

  String senhaAP = _senhaPortal;
  if (senhaAP.length() < 8) {
    Serial.println("[PortalWiFi] Senha do portal tem menos de 8 caracteres; usando \"configurar\".");
    senhaAP = "configurar";
    _senhaPortal = senhaAP;
  }

  WiFi.persistent(false);
  WiFi.setHostname(_cfg.hostname.c_str());
  WiFi.mode(WIFI_AP_STA);
  escanearRedes();
  WiFi.softAP(_cfg.hostname.c_str(), senhaAP.c_str());
  IPAddress ip = WiFi.softAPIP();
  Serial.printf("[PortalWiFi] Rede: %s  senha: %s  endereco: http://%s ou http://%s.local\n",
                _cfg.hostname.c_str(), senhaAP.c_str(), ip.toString().c_str(), _cfg.hostname.c_str());

  _dns = new DNSServer();
  _dns->start(53, "*", ip);                 // qualquer nome -> portal (abre sozinho no celular)
  if (MDNS.begin(_cfg.hostname.c_str())) {
    MDNS.addService("http", "tcp", 80);
  }

  _servidor = new WebServer(80);
  _servidor->on("/",       HTTP_GET,  [this]() { paginaRaiz(); });
  _servidor->on("/status", HTTP_GET,  [this]() { paginaStatus(); });
  _servidor->on("/salvar", HTTP_POST, [this]() { paginaSalvar(); });
  _servidor->on("/apagar", HTTP_POST, [this]() { paginaApagar(); });
  _servidor->on("/sair",   HTTP_POST, [this]() { paginaSair(); });
  _servidor->onNotFound([this]() {
    _servidor->sendHeader("Location", "http://192.168.4.1/");
    _servidor->send(302);
  });
  _servidor->begin();

  _ultimoAcesso = millis();
  notificar();

  for (;;) {
    _dns->processNextRequest();
    _servidor->handleClient();
    verificarTeste();

    if (_reiniciarEm > 0 && millis() > _reiniciarEm) ESP.restart();
    if (_estado != EstadoPortal::Testando && millis() - _ultimoAcesso > _tempoLimitePortal) {
      Serial.println("[PortalWiFi] Portal sem uso, reiniciando.");
      ESP.restart();
    }
    delay(2);
  }
}
