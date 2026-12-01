/*
  ProtocoloLab - exemplo de EMISSOR (qualquer placa)
  --------------------------------------------------
  Envia valores simulados a cada 2 s. Abra o Serial Monitor (9600):
    $LAB,1,Exemplo,0,t1:Cel:24.3,u1:%RH:58*xx
*/
#include <ProtocoloLab.h>

MensagemLab msg(Serial);

void setup()
{
  Serial.begin(9600);
  Serial.println(F("# exemplo do emissor LAB v1"));   // '#': o monitor ignora
}

void loop()
{
  float t = 24.0 + (millis() / 1000 % 10) / 10.0;     // valores de mentira
  float u = 55 + millis() / 1000 % 7;

  msg.iniciar("Exemplo");
  msg.medida("t1", "Cel", t, 1);
  msg.medida("u1", "%RH", u, 0);
  msg.enviar();
  delay(2000);
}
