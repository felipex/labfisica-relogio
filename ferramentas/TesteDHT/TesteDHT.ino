/*
  TesteDHT - diagnostico do DHT11 no ESP32, sem VGA e sem Wi-Fi
  -------------------------------------------------------------
  Biblioteca: "DHT sensor library for ESPx" (DHTesp)
  Serial Monitor: 115200

  Etapas:
    [1] Nivel do pino em repouso   -> testa fio, alimentacao e pull-up
    [2] Leitura como DHT11         -> 5 tentativas
    [3] Deteccao automatica        -> caso o sensor seja outro modelo
*/
#include <DHTesp.h>

const int PINO = 13;      // mesmo pino do config.h

DHTesp dht;

const char *nomeModelo(DHTesp::DHT_MODEL_t m)
{
  switch (m) {
    case DHTesp::DHT11: return "DHT11";
    case DHTesp::DHT22: return "DHT22";
    case DHTesp::AM2302: return "AM2302";
    case DHTesp::RHT03: return "RHT03";
    default: return "desconhecido";
  }
}

// [1] Sem ninguem puxando o fio, o pull-up deve manter o pino em ALTO
void testarRepouso()
{
  Serial.println("\n[1] Nivel do pino em repouso");

  pinMode(PINO, INPUT);                 // sem pull-up interno
  delay(50);
  int altosSem = 0;
  for (int i = 0; i < 20; i++) { altosSem += digitalRead(PINO); delay(5); }

  pinMode(PINO, INPUT_PULLUP);          // com pull-up interno
  delay(50);
  int altosCom = 0;
  for (int i = 0; i < 20; i++) { altosCom += digitalRead(PINO); delay(5); }

  Serial.printf("   sem pull-up interno: %d/20 leituras em ALTO\n", altosSem);
  Serial.printf("   com pull-up interno: %d/20 leituras em ALTO\n", altosCom);

  if (altosSem == 20) {
    Serial.println("   OK: existe pull-up externo (modulo ou resistor) e o fio parece ligado.");
  } else if (altosCom == 20) {
    Serial.println("   ATENCAO: so fica ALTO com o pull-up interno, que e fraco.");
    Serial.println("   -> Coloque um resistor de 10k entre DATA e VCC.");
  } else if (altosCom == 0) {
    Serial.println("   PROBLEMA: o pino fica em BAIXO mesmo com pull-up.");
    Serial.println("   -> DATA encostado no GND, sensor sem alimentacao, ou fio no pino errado.");
  } else {
    Serial.println("   PROBLEMA: nivel oscilando -> mau contato ou fio solto.");
  }
}

// [2] e [3] Tentativas de leitura
int tentarLer(int vezes)
{
  int acertos = 0;
  for (int i = 1; i <= vezes; i++) {
    delay(dht.getMinimumSamplingPeriod() + 200);
    TempAndHumidity v = dht.getTempAndHumidity();
    if (dht.getStatus() == DHTesp::ERROR_NONE) {
      acertos++;
      Serial.printf("   %d: OK  %.1f C  %.0f %%\n", i, v.temperature, v.humidity);
    } else {
      Serial.printf("   %d: FALHA (%s)\n", i, dht.getStatusString());
    }
  }
  return acertos;
}

void setup()
{
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n===== TESTE DHT =====");
  Serial.printf("Pino: GPIO%d\n", PINO);

  testarRepouso();

  Serial.println("\n[2] Lendo como DHT11 (aguarde ~2 s para estabilizar)...");
  dht.setup(PINO, DHTesp::DHT11);
  delay(2000);
  int ok11 = tentarLer(5);

  int okAuto = 0;
  if (ok11 == 0) {
    Serial.println("\n[3] Tentando deteccao automatica do modelo...");
    dht.setup(PINO, DHTesp::AUTO_DETECT);
    delay(2000);
    okAuto = tentarLer(5);
    Serial.printf("   modelo detectado: %s\n", nomeModelo(dht.getModel()));
  }

  Serial.println("\n===== RESULTADO =====");
  if (ok11 > 0) {
    Serial.printf("Sensor OK como DHT11 (%d/5). O problema esta na interacao com o\n", ok11);
    Serial.println("programa do relogio: me avise, que o proximo passo e por ai.");
  } else if (okAuto > 0) {
    Serial.printf("Funcionou como %s: troque o modelo no sensor.cpp.\n", nomeModelo(dht.getModel()));
  } else {
    Serial.println("Nenhuma leitura. Veja o resultado da etapa [1] e teste:");
    Serial.println("  - alimentar o sensor com 5V (o pull-up deve continuar no 3.3V!)");
    Serial.println("  - fios mais curtos / outro jumper");
  }
}

void loop()
{
  delay(1000);
}
