#include "receptor.h"
#include "config.h"
#include <Arduino.h>
#include <ProtocoloLab.h>
#include <math.h>
#include <string.h>

namespace {

  // Dados compartilhados entre a tarefa e o loop(): sempre dentro da trava
  portMUX_TYPE trava = portMUX_INITIALIZER_UNLOCKED;
  receptor::Dados dadosAtuais = { "", false, false, NAN, NAN, false };
  uint32_t versaoDados = 1;

  // Estado da tarefa
  bool temContador = false;
  uint32_t ultimoContador = 0;
  unsigned long ultimaNovidade = 0;

  bool mesmoFloat(float a, float b) { return (isnan(a) && isnan(b)) || a == b; }

  void gravar(const receptor::Dados &novo)
  {
    portENTER_CRITICAL(&trava);
    const receptor::Dados &a = dadosAtuais;
    bool mudou = a.recebeu != novo.recebeu || a.online != novo.online ||
                 a.falhaSensor != novo.falhaSensor || strcmp(a.nome, novo.nome) != 0 ||
                 !mesmoFloat(a.temperatura, novo.temperatura) ||
                 !mesmoFloat(a.umidade, novo.umidade);
    if (mudou) {
      dadosAtuais = novo;
      versaoDados++;
    }
    portEXIT_CRITICAL(&trava);
  }

  receptor::Dados copiarDados()
  {
    portENTER_CRITICAL(&trava);
    receptor::Dados d = dadosAtuais;
    portEXIT_CRITICAL(&trava);
    return d;
  }

  // Uma mensagem valida chegou: escolhe as medidas dos paineis fixos
  void processar(const MensagemLabLida &m)
  {
    if (!temContador || m.contador != ultimoContador) {
      temContador = true;
      ultimoContador = m.contador;
      ultimaNovidade = millis();
    }

    const MedidaLab *t = labProcurar(m, "Cel");   // 1a temperatura
    const MedidaLab *u = labProcurar(m, "%RH");   // 1a umidade

    receptor::Dados d = copiarDados();
    strncpy(d.nome, m.nome, sizeof(d.nome));
    d.nome[sizeof(d.nome) - 1] = '\0';
    d.recebeu = true;
    d.temperatura = (t && !t->falha) ? t->valor : NAN;
    d.umidade     = (u && !u->falha) ? u->valor : NAN;
    d.falhaSensor = (t && t->falha) || (u && u->falha);
    gravar(d);
  }

  // Contador parado ha TEMPO_SEM_DADOS_MS -> "sem dados"
  void verificarTempoLimite()
  {
    receptor::Dados d = copiarDados();
    d.online = temContador && (millis() - ultimaNovidade < TEMPO_SEM_DADOS_MS);
    if (!d.online) {
      d.temperatura = NAN;
      d.umidade = NAN;
    }
    gravar(d);
  }

#if MODO_DEMO
  // Imita um controlador: monta a linha com o proprio emissor da biblioteca
  // e passa pelo mesmo interpretador das mensagens reais
  class Texto : public Print {
  public:
    char buf[LAB_TAM_MAX_LINHA + 3];
    size_t n = 0;
    size_t write(uint8_t c) override {
      if (n < sizeof(buf) - 1) buf[n++] = (char)c;
      buf[n] = '\0';
      return 1;
    }
  };
#endif

  void tarefaReceptor(void *)
  {
#if MODO_DEMO
    Serial.println("[receptor] MODO_DEMO: mensagens simuladas");
    Texto texto;
    MensagemLab msg(texto);
    for (;;) {
      texto.n = 0;
      msg.iniciar("Demo");
      msg.medida("t1", "Cel", 25.0f + 3.0f * sinf(millis() / 10000.0f), 1);
      msg.medida("u1", "%RH", 60.0f + 15.0f * sinf(millis() / 15000.0f), 0);
      msg.enviar();
      MensagemLabLida m;
      if (labInterpretar(texto.buf, m)) processar(m);
      verificarTempoLimite();
      vTaskDelay(pdMS_TO_TICKS(2000));
    }
#else
    // So RX (TX = -1): o monitor apenas escuta
    Serial2.setRxBufferSize(512);
    Serial2.begin(BAUD_CONTROLADOR, SERIAL_8N1, PINO_RX_CONTROLADOR, -1);
    Serial.printf("[receptor] escutando no GPIO%d a %d baud\n",
                  PINO_RX_CONTROLADOR, BAUD_CONTROLADOR);

    char linha[LAB_TAM_MAX_LINHA + 1];
    int tamanho = 0;
    bool descartando = true;          // espera o primeiro '$'
    unsigned long ultimaVerificacao = 0;

    for (;;) {
      while (Serial2.available()) {
        char c = (char)Serial2.read();
        if (c == '$') {               // inicio de mensagem: sempre recomeca
          tamanho = 0;
          descartando = false;
        }
        if (descartando) continue;    // linhas de depuracao ('#'...) caem aqui

        if (c == '\n' || c == '\r') {
          if (tamanho > 0) {
            linha[tamanho] = '\0';
            MensagemLabLida m;
            if (labInterpretar(linha, m)) {
              processar(m);
            } else {
              Serial.printf("[receptor] linha descartada: %s\n", linha);
            }
          }
          tamanho = 0;
          descartando = true;
        } else if (tamanho < LAB_TAM_MAX_LINHA) {
          linha[tamanho++] = c;
        } else {                      // longa demais: descarta
          tamanho = 0;
          descartando = true;
        }
      }

      if (millis() - ultimaVerificacao >= 500) {
        ultimaVerificacao = millis();
        verificarTempoLimite();
      }
      vTaskDelay(pdMS_TO_TICKS(20));
    }
#endif
  }

}  // namespace (interno)

namespace receptor {

void iniciar()
{
  xTaskCreatePinnedToCore(tarefaReceptor, "receptor", 4096, nullptr, 1, nullptr,
                          RECEPTOR_NUCLEO);
}

bool obter(Dados &dados)
{
  dados = copiarDados();
  return dados.recebeu;
}

uint32_t versao()
{
  portENTER_CRITICAL(&trava);
  uint32_t v = versaoDados;
  portEXIT_CRITICAL(&trava);
  return v;
}

const char *aviso(const Dados &d)
{
  if (!d.recebeu)    return "aguardando o controlador...";
  if (!d.online)     return "sem dados do controlador";
  if (d.falhaSensor) return "falha no sensor";
  return nullptr;
}

}  // namespace receptor
