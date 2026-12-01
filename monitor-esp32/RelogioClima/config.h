/*
  config.h - todos os ajustes do RelogioClima num lugar so
  (as cores e posicoes da tela ficam no topo do tela.cpp)

  Pinos livres nesta placa: 2, 12, 13, 14, 34, 36
    34      -> RX: recebe as mensagens do controlador
    14      -> botao CONFIG
    2, 12, 13, 36 -> livres
*/
#pragma once

// ============================ REDE ============================
#define NOME_PROJETO        "relogio"        // "gaveta" na flash (mantem as credenciais ja salvas)
#define HOSTNAME_PADRAO     "labfisica-999"
#define SENHA_PORTAL        "fisica2026"     // senha da rede do portal (min. 8 caracteres)
#define REDE_PADRAO         "eduroam"

// Botao de configuracao: entre o GPIO14 e o GND, sem resistor (usa o
// pull-up interno). Segure por TEMPO_BOTAO_CONFIG_MS com o relogio rodando.
#define PINO_BOTAO_CONFIG     14
#define TEMPO_BOTAO_CONFIG_MS 1000

// ============================ HORA ============================
#define FUSO_SEGUNDOS       (-3 * 3600)      // Ceara: UTC-3, sem horario de verao
#define FUSO_TZ             "<-03>3"         // o mesmo fuso, no formato POSIX
#define REINICIAR_AS        3                // hora (0-23) do reinicio diario para ressincronizar; -1 = nunca

// ================= CONTROLADOR (Protocolo LAB v1) =================
// O controlador envia linhas "$LAB,..." pelo TX dele; aqui so recebemos.
// GPIO34 serve bem: so funciona como entrada, que e tudo o que o RX precisa.
// Controlador de 5 V (Uno): divisor de tensao 1k/2k no fio (veja PROTOCOLO.md).
#define PINO_RX_CONTROLADOR 34
#define BAUD_CONTROLADOR    9600
#define TEMPO_SEM_DADOS_MS  10000            // contador parado ha 10 s -> "sem dados"
#define RECEPTOR_NUCLEO     0                // nucleo da tarefa (o VGA usa o outro)

#define MODO_DEMO           0                // 1 = mensagens simuladas, sem controlador
