/*
  TestePino - teste de um GPIO com multimetro, osciloscopio ou jumper
  -------------------------------------------------------------------
  Serial Monitor: 115200, com "Nova linha" ligado.

  Comandos:
    s     SAIDA: o pino alterna 0 V / 3,3 V a cada 2 s
          -> meca com o multimetro entre o pino e o GND
    q     SAIDA rapida: onda quadrada de 500 Hz (para osciloscopio)
    e     ENTRADA sem pull-up: mostra o nivel lido
          -> encoste um jumper do pino no 3,3 V e depois no GND
    u     ENTRADA com pull-up interno
    p13   troca o pino testado (ex.: p13, p14, p27)

  Pinos que NAO devem ser testados como saida: 6 a 11 (memoria flash).
  Pinos 34 a 39 so funcionam como entrada.
*/

int pino = 13;
char modo = 'e';
unsigned long ultimo = 0;
bool nivel = false;

void aplicarModo()
{
  switch (modo) {
    case 's':
    case 'q':
      if (pino >= 34) {
        Serial.printf("GPIO%d so funciona como entrada.\n", pino);
        modo = 'e';
        pinMode(pino, INPUT);
        return;
      }
      pinMode(pino, OUTPUT);
      Serial.printf("GPIO%d como SAIDA (%s)\n", pino,
                    modo == 's' ? "alterna a cada 2 s" : "500 Hz");
      break;
    case 'u':
      pinMode(pino, INPUT_PULLUP);
      Serial.printf("GPIO%d como ENTRADA com pull-up\n", pino);
      break;
    default:
      pinMode(pino, INPUT);
      Serial.printf("GPIO%d como ENTRADA sem pull-up\n", pino);
      break;
  }
}

void lerComando()
{
  if (!Serial.available()) return;
  String c = Serial.readStringUntil('\n');
  c.trim();
  if (c.length() == 0) return;

  if (c[0] == 'p') {
    int novo = c.substring(1).toInt();
    if (novo < 0 || novo > 39 || (novo >= 6 && novo <= 11)) {
      Serial.println("Pino invalido.");
      return;
    }
    pinMode(pino, INPUT);   // solta o pino anterior
    pino = novo;
  } else if (strchr("sqeu", c[0])) {
    modo = c[0];
  } else {
    Serial.println("Comandos: s, q, e, u, p<numero>");
    return;
  }
  aplicarModo();
}

void setup()
{
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n===== TESTE DE PINO =====");
  Serial.println("Comandos: s (saida lenta), q (saida 500 Hz), e (entrada),");
  Serial.println("          u (entrada c/ pull-up), p<numero> (trocar pino)");
  aplicarModo();
}

void loop()
{
  lerComando();

  if (modo == 's') {
    if (millis() - ultimo >= 2000) {
      ultimo = millis();
      nivel = !nivel;
      digitalWrite(pino, nivel);
      Serial.printf("GPIO%d = %s  (o multimetro deve marcar ~%s)\n", pino,
                    nivel ? "ALTO" : "BAIXO", nivel ? "3,3 V" : "0 V");
    }
  } else if (modo == 'q') {
    digitalWrite(pino, HIGH);
    delayMicroseconds(1000);
    digitalWrite(pino, LOW);
    delayMicroseconds(1000);
  } else {
    if (millis() - ultimo >= 300) {
      ultimo = millis();
      Serial.printf("GPIO%d le: %s\n", pino, digitalRead(pino) ? "ALTO" : "BAIXO");
    }
  }
}
