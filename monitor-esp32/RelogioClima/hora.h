/*
  hora.h - relogio do ESP32: acerto pela internet (NTP) ou pela hora
  da compilacao, e reinicio diario para ressincronizar.
*/
#pragma once

#include <time.h>

namespace hora {

  // Acerta o relogio. comRede = true: tenta o NTP (o Wi-Fi precisa
  // estar conectado). Se falhar, ou sem rede, usa a hora da compilacao.
  void iniciar(bool comRede);

  bool daRede();                       // true se a hora veio do NTP
  const char *textoSincronizacao();    // ex.: "25/11 14:59" (vazio se nao sincronizou)

  // Chamar no loop(). Devolve true quando o segundo muda.
  // Tambem cuida do reinicio diario (REINICIAR_AS no config.h).
  bool atualizar();
  const struct tm &agora();            // hora lida no ultimo atualizar()

}
