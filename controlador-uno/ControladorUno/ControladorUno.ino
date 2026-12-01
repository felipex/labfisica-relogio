/*
  ControladorUno - le o DHT11 e envia pelo Protocolo LAB v1
  ---------------------------------------------------------
  Placa: Arduino Uno
  Bibliotecas:
    - "DHT sensor library" (Adafruit) + "Adafruit Unified Sensor"
    - ProtocoloLab (pasta libraries/ do repositorio)

  As mensagens saem pela serial principal (pino TX = D1), a 9600 baud.
  Por isso o Serial Monitor do PC mostra exatamente o que o monitor
  recebe. Linhas que comecam com '#' sao so para voce: o monitor ignora.

  LIGACOES
    DHT11 (4 pinos, de frente, da esquerda para a direita):
      1 VCC  -> 5V
      2 DATA -> D2, e resistor de 10k entre D2 e 5V
      3      -> nao ligar
      4 GND  -> GND

    Uno -> monitor (ESP32), com divisor de tensao (5 V -> 3,3 V):
      Uno TX (D1) --[ 1k ]--+-- ESP32 GPIO34
                            |
                          [ 2k ]
                            |
      Uno GND --------------+-- ESP32 GND   (GND comum e obrigatorio!)

  Dica: para gravar o Uno nao e preciso desligar o fio do TX.
*/
#include <DHT.h>
#include <ProtocoloLab.h>

// ===================== AJUSTES =====================
#define NOME_CONTROLADOR  "Bancada1"   // ate 12 caracteres, sem $ , : *
#define PINO_DHT          2
#define TIPO_DHT          DHT11
#define INTERVALO_MS      2000         // DHT11: no minimo 1 s entre leituras
// ===================================================

DHT dht(PINO_DHT, TIPO_DHT);
MensagemLab msg(Serial);

void setup()
{
  Serial.begin(9600);
  Serial.println(F("# Controlador " NOME_CONTROLADOR " - Protocolo LAB v1"));
  dht.begin();
  delay(1500);                         // o DHT11 precisa de ~1 s apos ligar
}

void loop()
{
  static unsigned long ultimo = 0;
  if (millis() - ultimo < INTERVALO_MS) return;
  ultimo = millis();

  float t = dht.readTemperature();     // NAN se falhar
  float u = dht.readHumidity();

  msg.iniciar(NOME_CONTROLADOR);
  msg.medida("t1", "Cel", t, 1);
  msg.medida("u1", "%RH", u, 0);
  msg.enviar();

  if (isnan(t) || isnan(u)) {
    Serial.println(F("# falha na leitura do DHT11"));
  }
}
