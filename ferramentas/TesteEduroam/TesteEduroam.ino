/*
  Teste de conexao ao eduroam (WPA2-Enterprise) com ESP32
  -------------------------------------------------------
  Placa: ESP32 Dev Module (core ESP32 2.0.17)
  Saida: Serial Monitor a 115200 baud (sem VGA, so diagnostico)

  Antes de compilar:
    1. Copie credenciais_exemplo.h para credenciais.h e preencha usuario
       e senha (o credenciais.h esta no .gitignore: nao vai para o git)
    2. Envie o sketch
    3. Abra o Serial Monitor (115200) e aperte o botao EN/RST da placa
       Lembre: FECHE o Serial Monitor antes de cada novo upload!

  Etapas do teste:
    [1] Procura redes "eduroam" ao alcance e mostra o sinal
    [2] Conecta com usuario/senha (PEAP ou TTLS, o ESP32 negocia sozinho)
    [3] Mostra IP, gateway, DNS
    [4] Acerta a hora pela internet (NTP) no fuso do Ceara (UTC-3)
    [5] Testa acesso a um site (HTTP)
    [6] Mostra memoria livre (importante para usar junto com o VGA)
*/

#include <WiFi.h>
#include "esp_wpa2.h"
#include "time.h"
#include "credenciais.h"

const char *SSID = "eduroam";
const unsigned long TEMPO_LIMITE_CONEXAO = 30000;   // 30 s

// Motivo da ultima desconexao (preenchido pelo evento do Wi-Fi)
volatile int ultimoMotivo = -1;

// ------------------------------------------------------------
// Traduz o codigo de desconexao do ESP32 para algo legivel
// ------------------------------------------------------------
const char *explicarMotivo(int motivo)
{
  switch (motivo) {
    case 2:   return "autenticacao expirou (AUTH_EXPIRE)";
    case 4:   return "inativo por muito tempo";
    case 8:   return "desconectado pelo proprio ESP32";
    case 15:  return "4-way handshake falhou: senha ou chave incorreta";
    case 23:  return "autenticacao 802.1X falhou: usuario/senha/identidade errados";
    case 200: return "beacon timeout: sinal fraco ou AP sumiu";
    case 201: return "rede nao encontrada (NO_AP_FOUND)";
    case 202: return "falha de autenticacao (AUTH_FAIL): usuario/senha errados?";
    case 203: return "falha de associacao (ASSOC_FAIL)";
    case 204: return "handshake timeout: servidor nao respondeu / credenciais recusadas";
    case 205: return "conexao falhou";
    default:  return "veja a lista 'wifi_err_reason_t' na documentacao do ESP-IDF";
  }
}

void eventoWiFi(WiFiEvent_t evento, WiFiEventInfo_t info)
{
  switch (evento) {
    case ARDUINO_EVENT_WIFI_STA_CONNECTED:
      Serial.println("   -> associado ao ponto de acesso, autenticando...");
      break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      Serial.println("   -> recebeu endereco IP");
      break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      ultimoMotivo = info.wifi_sta_disconnected.reason;
      Serial.printf("   -> desconectado, motivo %d: %s\n",
                    ultimoMotivo, explicarMotivo(ultimoMotivo));
      break;
    default:
      break;
  }
}

// ------------------------------------------------------------
// [1] Procura redes eduroam
// ------------------------------------------------------------
bool procurarEduroam()
{
  Serial.println("\n[1] Procurando redes...");
  int n = WiFi.scanNetworks();
  int encontradas = 0;

  for (int i = 0; i < n; i++) {
    if (WiFi.SSID(i) == SSID) {
      encontradas++;
      int rssi = WiFi.RSSI(i);
      const char *qualidade = rssi > -60 ? "otimo" : rssi > -70 ? "bom" :
                              rssi > -80 ? "fraco" : "muito fraco";
      bool enterprise = WiFi.encryptionType(i) == WIFI_AUTH_WPA2_ENTERPRISE;
      Serial.printf("   eduroam  canal %2d  sinal %d dBm (%s)  %s\n",
                    WiFi.channel(i), rssi, qualidade,
                    enterprise ? "WPA2-Enterprise" : "(tipo inesperado!)");
    }
  }
  Serial.printf("   %d redes no total, %d pontos de acesso eduroam\n", n, encontradas);
  WiFi.scanDelete();
  return encontradas > 0;
}

// ------------------------------------------------------------
// [2] Conecta com WPA2-Enterprise
// ------------------------------------------------------------
bool conectarEduroam()
{
  Serial.println("\n[2] Conectando ao eduroam...");
  Serial.printf("   usuario: %s\n", EDUROAM_USUARIO);

  WiFi.disconnect(true);
  WiFi.mode(WIFI_STA);

  const char *identidade = EDUROAM_IDENTIDADE;
  const char *usuario    = EDUROAM_USUARIO;
  const char *senha      = EDUROAM_SENHA;
  const char *ca         = EDUROAM_CA_PEM;

  esp_wifi_sta_wpa2_ent_set_identity((uint8_t *)identidade, strlen(identidade));
  esp_wifi_sta_wpa2_ent_set_username((uint8_t *)usuario, strlen(usuario));
  esp_wifi_sta_wpa2_ent_set_password((uint8_t *)senha, strlen(senha));

  if (strlen(ca) > 0) {
    // O tamanho inclui o '\0' final, exigido pelo ESP-IDF
    esp_wifi_sta_wpa2_ent_set_ca_cert((uint8_t *)ca, strlen(ca) + 1);
    Serial.println("   verificando certificado do servidor: SIM");
  } else {
    Serial.println("   verificando certificado do servidor: NAO (menos seguro)");
  }

  esp_wifi_sta_wpa2_ent_enable();
  WiFi.begin(SSID);

  unsigned long inicio = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - inicio > TEMPO_LIMITE_CONEXAO) {
      Serial.println("\n   FALHOU: tempo esgotado.");
      if (ultimoMotivo >= 0) {
        Serial.printf("   Ultimo motivo: %d - %s\n", ultimoMotivo, explicarMotivo(ultimoMotivo));
      }
      return false;
    }
    Serial.print(".");
    delay(500);
  }
  Serial.printf("\n   CONECTADO em %.1f s\n", (millis() - inicio) / 1000.0);
  return true;
}

// ------------------------------------------------------------
// [3] Informacoes da rede
// ------------------------------------------------------------
void mostrarRede()
{
  Serial.println("\n[3] Dados da conexao:");
  Serial.print("   IP:       "); Serial.println(WiFi.localIP());
  Serial.print("   Gateway:  "); Serial.println(WiFi.gatewayIP());
  Serial.print("   DNS:      "); Serial.println(WiFi.dnsIP());
  Serial.print("   MAC:      "); Serial.println(WiFi.macAddress());
  Serial.printf("   Sinal:    %d dBm\n", WiFi.RSSI());
}

// ------------------------------------------------------------
// [4] Hora pela internet
// ------------------------------------------------------------
bool acertarHora()
{
  Serial.println("\n[4] Sincronizando hora (NTP)...");
  // Fuso -3 h, sem horario de verao. Servidores do NTP.br e reservas.
  configTime(-3 * 3600, 0, "a.st1.ntp.br", "pool.ntp.org", "time.google.com");

  struct tm agora;
  if (!getLocalTime(&agora, 15000)) {
    Serial.println("   FALHOU: sem resposta do NTP.");
    Serial.println("   A rede pode bloquear a porta 123/UDP. Fale com a TI ou use um RTC DS3231.");
    return false;
  }
  char texto[40];
  strftime(texto, sizeof(texto), "%d/%m/%Y %H:%M:%S", &agora);
  Serial.printf("   OK: %s (horario de Brasilia/Fortaleza)\n", texto);
  return true;
}

// ------------------------------------------------------------
// [5] Acesso a um site
// ------------------------------------------------------------
bool testarInternet()
{
  Serial.println("\n[5] Testando acesso a internet (HTTP)...");
  WiFiClient cliente;
  const char *servidor = "example.com";

  IPAddress ip;
  if (!WiFi.hostByName(servidor, ip)) {
    Serial.println("   FALHOU: DNS nao resolveu o nome.");
    return false;
  }
  Serial.print("   DNS ok: example.com = "); Serial.println(ip);

  if (!cliente.connect(servidor, 80, 5000)) {
    Serial.println("   FALHOU: nao conectou na porta 80.");
    return false;
  }
  cliente.print("HEAD / HTTP/1.1\r\nHost: example.com\r\nConnection: close\r\n\r\n");

  unsigned long inicio = millis();
  while (!cliente.available() && millis() - inicio < 5000) delay(10);
  String linha = cliente.readStringUntil('\n');
  cliente.stop();

  if (linha.length() == 0) {
    Serial.println("   FALHOU: servidor nao respondeu.");
    return false;
  }
  linha.trim();
  Serial.printf("   Resposta: %s\n", linha.c_str());
  return linha.indexOf("200") > 0;
}

// ------------------------------------------------------------
// [6] Memoria
// ------------------------------------------------------------
void mostrarMemoria(const char *momento)
{
  Serial.printf("   Memoria livre %s: %u bytes (maior bloco: %u)\n", momento,
                ESP.getFreeHeap(), ESP.getMaxAllocHeap());
}

// ------------------------------------------------------------
void setup()
{
  Serial.begin(115200);
  delay(1500);   // tempo para abrir o Serial Monitor
  Serial.println("\n==============================================");
  Serial.println("  TESTE EDUROAM - ESP32");
  Serial.println("==============================================");

  WiFi.onEvent(eventoWiFi);
  WiFi.mode(WIFI_STA);

  Serial.println("\n[6] Memoria");
  mostrarMemoria("antes do Wi-Fi");

  bool okRede = procurarEduroam();
  if (!okRede) {
    Serial.println("   Nenhum eduroam encontrado. Verifique se esta ao alcance.");
  }

  bool okConexao = okRede && conectarEduroam();
  bool okHora = false, okInternet = false;

  if (okConexao) {
    mostrarRede();
    okHora = acertarHora();
    okInternet = testarInternet();
    Serial.println();
    mostrarMemoria("com Wi-Fi ligado");
  }

  // Resumo final
  Serial.println("\n================== RESUMO ==================");
  Serial.printf("  Rede eduroam encontrada : %s\n", okRede     ? "SIM" : "NAO");
  Serial.printf("  Autenticacao/conexao    : %s\n", okConexao  ? "SIM" : "NAO");
  Serial.printf("  Hora via NTP            : %s\n", okHora     ? "SIM" : "NAO");
  Serial.printf("  Acesso a internet       : %s\n", okInternet ? "SIM" : "NAO");
  Serial.println("============================================");

  if (okConexao && !okInternet) {
    Serial.println("Conectou, mas sem internet: pode haver portal de login ou bloqueio.");
  }
  Serial.println("\nA hora sera mostrada a cada 10 s. Aperte EN/RST para repetir o teste.");
}

void loop()
{
  static unsigned long ultimo = 0;
  if (millis() - ultimo >= 10000) {
    ultimo = millis();
    struct tm agora;
    if (getLocalTime(&agora, 100)) {
      char texto[40];
      strftime(texto, sizeof(texto), "%d/%m/%Y %H:%M:%S", &agora);
      Serial.printf("%s  |  Wi-Fi: %s  |  sinal %d dBm\n", texto,
                    WiFi.status() == WL_CONNECTED ? "conectado" : "DESCONECTADO",
                    WiFi.RSSI());
    } else {
      Serial.printf("(sem hora)  |  Wi-Fi: %s\n",
                    WiFi.status() == WL_CONNECTED ? "conectado" : "DESCONECTADO");
    }
  }
  delay(100);
}
