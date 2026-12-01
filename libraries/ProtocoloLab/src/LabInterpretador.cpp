#include "LabInterpretador.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace {

  const int MAX_CAMPOS = 4 + LAB_MAX_MEDIDAS;   // LAB, versao, nome, contador + medidas

  int valorHex(char c)
  {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
  }

  // Converte texto em numero; false se nao for um numero completo.
  // (strtod, e nao strtof, porque o AVR so tem strtod)
  bool lerNumero(const char *s, float &valor)
  {
    char *fim;
    double v = strtod(s, &fim);
    if (fim == s || *fim != '\0') return false;
    valor = (float)v;
    return true;
  }

  bool soDigitos(const char *s)
  {
    if (*s == '\0') return false;
    for (; *s; s++) if (*s < '0' || *s > '9') return false;
    return true;
  }

  // Caracteres proibidos dentro de nome/id/unidade
  bool textoValido(const char *s, size_t minimo, size_t maximo)
  {
    size_t n = strlen(s);
    if (n < minimo || n > maximo) return false;
    for (; *s; s++) {
      if (*s == '$' || *s == ',' || *s == ':' || *s == '*' || (unsigned char)*s < 32) return false;
    }
    return true;
  }

}  // namespace

bool labInterpretar(const char *entrada, MensagemLabLida &m)
{
  // 0. Ignora "\r\n" no fim
  size_t n = strlen(entrada);
  while (n > 0 && (entrada[n - 1] == '\n' || entrada[n - 1] == '\r')) n--;

  // 1. Moldura: $...*HH
  if (n < 4 || n > LAB_TAM_MAX_LINHA || entrada[0] != '$') return false;
  if (entrada[n - 3] != '*') return false;                 // exatamente 2 digitos apos '*'
  int h1 = valorHex(entrada[n - 2]), h2 = valorHex(entrada[n - 1]);
  if (h1 < 0 || h2 < 0) return false;

  // 2. Soma de verificacao: XOR de tudo entre '$' e '*'
  uint8_t cs = 0;
  for (size_t i = 1; i < n - 3; i++) cs ^= (uint8_t)entrada[i];
  if (cs != (uint8_t)(h1 * 16 + h2)) return false;

  // 3. Separa os campos por virgula, numa copia
  char copia[LAB_TAM_MAX_LINHA + 1];
  size_t tamCorpo = n - 4;                                 // sem '$' e sem "*HH"
  memcpy(copia, entrada + 1, tamCorpo);
  copia[tamCorpo] = '\0';

  char *campos[MAX_CAMPOS];
  int qtd = 0;
  char *p = copia;
  while (true) {
    if (qtd == MAX_CAMPOS) return false;                   // campos demais
    campos[qtd++] = p;
    char *virgula = strchr(p, ',');
    if (!virgula) break;
    *virgula = '\0';
    p = virgula + 1;
  }
  if (qtd < 5) return false;                               // falta pelo menos 1 medida

  // 4. Cabecalho: LAB, versao, nome, contador
  if (strcmp(campos[0], "LAB") != 0) return false;
  if (!soDigitos(campos[1]) || strtoul(campos[1], nullptr, 10) != LAB_VERSAO) return false;
  if (!textoValido(campos[2], 1, LAB_NOME_MAX)) return false;
  strcpy(m.nome, campos[2]);
  if (!soDigitos(campos[3])) return false;
  m.contador = strtoul(campos[3], nullptr, 10);

  // 5. Medidas: id:unidade:valor (valor vazio = falha)
  m.quantidade = 0;
  for (int i = 4; i < qtd; i++) {
    char *id = campos[i];
    char *dp1 = strchr(id, ':');
    if (!dp1) return false;
    *dp1 = '\0';
    char *unidade = dp1 + 1;
    char *dp2 = strchr(unidade, ':');
    if (!dp2) return false;
    *dp2 = '\0';
    char *textoValor = dp2 + 1;

    if (!textoValido(id, 1, LAB_ID_MAX)) return false;
    if (!textoValido(unidade, 1, LAB_UNIDADE_MAX)) return false;

    MedidaLab &md = m.medidas[m.quantidade];
    strcpy(md.id, id);
    strcpy(md.unidade, unidade);
    if (*textoValor == '\0') {
      md.falha = true;
      md.valor = NAN;
    } else {
      if (!lerNumero(textoValor, md.valor)) return false;
      md.falha = false;
    }
    m.quantidade++;
  }
  return true;
}

const MedidaLab *labProcurar(const MensagemLabLida &m, const char *unidade)
{
  for (uint8_t i = 0; i < m.quantidade; i++) {
    if (strcmp(m.medidas[i].unidade, unidade) == 0) return &m.medidas[i];
  }
  return nullptr;
}
