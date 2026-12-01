/*
  receptor.h - recebe as medidas do controlador (Protocolo LAB v1)

  Le a UART2 no pino PINO_RX_CONTROLADOR (config.h), numa tarefa no
  nucleo RECEPTOR_NUCLEO. Cada linha "$LAB,..." e conferida pela
  biblioteca ProtocoloLab; linhas com erro sao descartadas.

  Paineis fixos (v1): a 1a medida "Cel" vira a temperatura e a 1a
  medida "%RH" vira a umidade. Outras unidades sao ignoradas.
*/
#pragma once

#include <stdint.h>

namespace receptor {

  struct Dados {
    char  nome[13];        // nome do controlador
    bool  recebeu;         // ja chegou alguma mensagem valida
    bool  online;          // mensagens novas chegando
    float temperatura;     // °C, NAN se nao ha ou falhou
    float umidade;         // %,  NAN se nao ha ou falhou
    bool  falhaSensor;     // alguma medida chegou vazia (sensor falhou)
  };

  void iniciar();                              // cria a tarefa
  bool obter(Dados &dados);                    // copia os dados atuais
  uint32_t versao();                           // muda sempre que os dados mudam
  const char *aviso(const Dados &dados);       // texto curto p/ a tela, ou nullptr

}
