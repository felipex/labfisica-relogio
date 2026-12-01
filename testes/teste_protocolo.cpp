/*
  teste_protocolo.cpp - testes da biblioteca ProtocoloLab no PC
  =============================================================
  Confere que o EMISSOR (lado do controlador) e o INTERPRETADOR (lado
  do monitor) concordam, e que linhas defeituosas sao rejeitadas.

    make testar          (na raiz do repositorio)

  Sai com codigo 0 se tudo passar, 1 se algum teste falhar.
*/
#include "Arduino.h"
#include "ProtocoloLab.h"
#include <string>

static int falhas = 0, total = 0;

static void confere(bool condicao, const char *descricao)
{
  total++;
  printf("  [%s] %s\n", condicao ? " ok " : "FALHOU", descricao);
  if (!condicao) falhas++;
}

// Print que guarda tudo numa string
struct Captura : Print {
  std::string s;
  size_t write(uint8_t c) override { s += (char)c; return 1; }
};

static bool aceita(const char *linha)
{
  MensagemLabLida m;
  return labInterpretar(linha, m);
}

// Calcula a soma de verificacao certa, para testar so a regra em questao
static std::string comSoma(const std::string &corpo)
{
  uint8_t cs = 0;
  for (char c : corpo) cs ^= (uint8_t)c;
  char hex[4];
  snprintf(hex, sizeof hex, "%02X", cs);
  return "$" + corpo + "*" + hex;
}

int main()
{
  printf("Emissor -> Interpretador\n");
  {
    Captura c;
    MensagemLab msg(c);
    msg.iniciar("Bancada1");
    msg.medida("t1", "Cel", 23.5f, 1);
    msg.medida("u1", "%RH", 61.0f, 0);
    msg.enviar();
    printf("  gerado: %s", c.s.c_str());

    MensagemLabLida m;
    confere(labInterpretar(c.s.c_str(), m), "linha do emissor e aceita (com \\r\\n)");
    confere(strcmp(m.nome, "Bancada1") == 0, "nome chega igual");
    confere(m.contador == 0 && m.quantidade == 2, "contador 0 e 2 medidas");
    const MedidaLab *t = labProcurar(m, "Cel");
    const MedidaLab *u = labProcurar(m, "%RH");
    confere(t && !t->falha && fabsf(t->valor - 23.5f) < 0.01f, "temperatura 23.5");
    confere(u && !u->falha && fabsf(u->valor - 61.0f) < 0.01f, "umidade 61");
    confere(labProcurar(m, "hPa") == nullptr, "unidade ausente devolve nullptr");

    c.s.clear();
    msg.iniciar("Bancada1");
    msg.medida("t1", "Cel", NAN, 1);
    msg.medida("u1", "%RH", NAN, 0);
    msg.enviar();
    confere(labInterpretar(c.s.c_str(), m), "falha de sensor (valor vazio) e aceita");
    confere(m.contador == 1, "contador incrementa a cada envio");
    confere(m.medidas[0].falha && isnan(m.medidas[0].valor), "valor vazio vira falha + NAN");

    c.s.clear();
    msg.iniciar("B");
    msg.medida("t1", "Cel", -4.0f, 1);
    msg.medida("luz", "lx", 350.0f, 0);
    msg.enviar();
    confere(labInterpretar(c.s.c_str(), m) && fabsf(labProcurar(m, "Cel")->valor + 4.0f) < 0.01f,
            "valor negativo e unidade extra (lx)");
  }

  printf("Exemplos do PROTOCOLO.md\n");
  confere(aceita("$LAB,1,Bancada1,42,t1:Cel:23.5,u1:%RH:61*46"), "leitura normal (*46)");
  confere(aceita("$LAB,1,Bancada1,43,t1:Cel:,u1:%RH:*5A"), "sensor falhou (*5A)");

  printf("Linhas que devem ser rejeitadas\n");
  confere(!aceita("$LAB,1,Bancada1,42,t1:Cel:28.5,u1:%RH:61*46"), "um caractere corrompido");
  confere(!aceita("$LAB,1,Bancada1,42,t1:Cel:23.5"), "sem soma de verificacao");
  confere(!aceita("# falha na leitura do DHT11"), "linha de depuracao");
  confere(!aceita(comSoma("LAB,2,Bancada1,42,t1:Cel:23.5").c_str()), "versao 2");
  confere(!aceita(comSoma("XYZ,1,Bancada1,42,t1:Cel:23.5").c_str()), "tipo diferente de LAB");
  confere(!aceita(comSoma("LAB,1,Bancada1,42").c_str()), "sem nenhuma medida");
  confere(!aceita(comSoma("LAB,1,Bancada1,4x,t1:Cel:1").c_str()), "contador nao numerico");
  confere(!aceita(comSoma("LAB,1,Bancada1,42,t1:Cel:abc").c_str()), "valor nao numerico");
  confere(!aceita(comSoma("LAB,1,NomeMuitoLongo13,1,t1:Cel:1").c_str()), "nome com 13+ caracteres");
  confere(!aceita(comSoma("LAB,1,,1,t1:Cel:1").c_str()), "nome vazio");
  confere(!aceita(comSoma("LAB,1,B,1,t1Cel1").c_str()), "medida sem ':'");
  confere(!aceita(comSoma("LAB,1,B,1,:Cel:1").c_str()), "id vazio");
  confere(!aceita(comSoma("LAB,1,B,1,a:Cel:1,b:Cel:1,c:Cel:1,d:Cel:1,e:Cel:1,f:Cel:1,g:Cel:1,h:Cel:1,i:Cel:1").c_str()),
          "9 medidas (maximo 8)");
  {
    std::string longa = "LAB,1,B,1,t1:Cel:1";
    while (longa.size() < 130) longa += "0";
    confere(!aceita(comSoma(longa).c_str()), "mais de 120 caracteres");
  }

  printf("\n%d de %d testes passaram.\n", total - falhas, total);
  return falhas == 0 ? 0 : 1;
}
