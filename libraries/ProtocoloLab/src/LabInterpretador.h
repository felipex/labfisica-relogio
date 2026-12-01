/*
  LabInterpretador.h - confere e interpreta mensagens do Protocolo LAB v1
  ======================================================================
  Lado do MONITOR (ou de qualquer placa que receba as mensagens).
  C++ puro, sem depender do Arduino: tambem compila no PC, para testes.

    MensagemLabLida m;
    if (labInterpretar("$LAB,1,Bancada1,42,t1:Cel:23.5*..", m)) {
      const MedidaLab *t = labProcurar(m, "Cel");   // 1a medida em °C
      if (t && !t->falha) usar(t->valor);
    }
*/
#pragma once

#include <stdint.h>
#include "LabProtocolo.h"

struct MedidaLab {
  char  id[LAB_ID_MAX + 1];             // ex.: "t1"
  char  unidade[LAB_UNIDADE_MAX + 1];   // ex.: "Cel"
  float valor;                          // NAN quando falha == true
  bool  falha;                          // valor veio vazio: o sensor falhou
};

struct MensagemLabLida {
  char      nome[LAB_NOME_MAX + 1];
  uint32_t  contador;
  uint8_t   quantidade;                 // medidas validas em 'medidas'
  MedidaLab medidas[LAB_MAX_MEDIDAS];
};

// Confere moldura, soma de verificacao, versao e campos de uma linha
// (com ou sem "\r\n" no fim). Devolve false se a linha for invalida.
bool labInterpretar(const char *linha, MensagemLabLida &m);

// Primeira medida com a unidade pedida, ou nullptr se nao houver
const MedidaLab *labProcurar(const MensagemLabLida &m, const char *unidade);
