#include "hora.h"
#include "config.h"
#include <Arduino.h>
#include <sys/time.h>

namespace {
  bool horaDaRede = false;
  char textoSinc[16] = "";
  time_t ultimoSegundo = 0;
  struct tm atual = {};

  // Usa a data/hora da compilacao (__DATE__ e __TIME__)
  void ajustarPelaCompilacao()
  {
    const char *MESES = "JanFebMarAprMayJunJulAugSepOctNovDec";
    char mes[4];
    int dia, ano, h, m, s;
    sscanf(__DATE__, "%3s %d %d", mes, &dia, &ano);   // ex.: "Nov 25 2026"
    sscanf(__TIME__, "%d:%d:%d", &h, &m, &s);         // ex.: "14:33:07"

    struct tm t = {};
    t.tm_year = ano - 1900;
    t.tm_mon  = (strstr(MESES, mes) - MESES) / 3;
    t.tm_mday = dia;
    t.tm_hour = h;
    t.tm_min  = m;
    t.tm_sec  = s;
    t.tm_isdst = 0;

    struct timeval tv = { mktime(&t), 0 };
    settimeofday(&tv, nullptr);
  }

  void verificarReinicioDiario()
  {
#if REINICIAR_AS >= 0
    // millis() > 2 min evita reiniciar em loop logo apos ligar
    if (atual.tm_hour == REINICIAR_AS && atual.tm_min == 0 && atual.tm_sec == 0 &&
        millis() > 120000) {
      Serial.println("[hora] Reinicio diario para ressincronizar...");
      delay(100);
      ESP.restart();
    }
#endif
  }
}

namespace hora {

void iniciar(bool comRede)
{
  if (comRede) {
    configTime(FUSO_SEGUNDOS, 0, "a.st1.ntp.br", "pool.ntp.org", "time.google.com");
    struct tm t;
    if (getLocalTime(&t, 15000)) {
      horaDaRede = true;
      strftime(textoSinc, sizeof(textoSinc), "%d/%m %H:%M", &t);
      Serial.printf("[hora] Sincronizada pela rede: %s\n", textoSinc);
    } else {
      Serial.println("[hora] NTP sem resposta.");
    }
  }

  if (!horaDaRede) {
    setenv("TZ", FUSO_TZ, 1);
    tzset();
    ajustarPelaCompilacao();
    Serial.println("[hora] Usando a hora da compilacao.");
  }
}

bool daRede()                     { return horaDaRede; }
const char *textoSincronizacao()  { return textoSinc; }
const struct tm &agora()          { return atual; }

bool atualizar()
{
  time_t t = time(nullptr);
  if (t == ultimoSegundo) return false;
  ultimoSegundo = t;
  localtime_r(&t, &atual);
  verificarReinicioDiario();
  return true;
}

}  // namespace hora
