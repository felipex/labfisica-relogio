/*
  ProtocoloLab - exemplo de INTERPRETADOR ("farejador")
  -----------------------------------------------------
  Le linhas pela Serial (9600) e mostra o que entendeu. Util para
  testar um controlador novo: digite ou cole uma linha no Serial
  Monitor, por exemplo:
    $LAB,1,Bancada1,42,t1:Cel:23.5,u1:%RH:61*46
*/
#include <ProtocoloLab.h>

char linha[LAB_TAM_MAX_LINHA + 3];
int tamanho = 0;

void mostrar(const MensagemLabLida &m)
{
  Serial.print(F("OK  nome="));
  Serial.print(m.nome);
  Serial.print(F("  contador="));
  Serial.println(m.contador);
  for (uint8_t i = 0; i < m.quantidade; i++) {
    const MedidaLab &md = m.medidas[i];
    Serial.print(F("    "));
    Serial.print(md.id);
    Serial.print(F(" ["));
    Serial.print(md.unidade);
    Serial.print(F("] = "));
    if (md.falha) Serial.println(F("FALHA"));
    else          Serial.println(md.valor, 2);
  }
}

void setup()
{
  Serial.begin(9600);
  Serial.println(F("# cole uma linha $LAB,... e tecle Enter"));
}

void loop()
{
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (tamanho == 0) continue;
      linha[tamanho] = '\0';
      MensagemLabLida m;
      if (labInterpretar(linha, m)) mostrar(m);
      else { Serial.print(F("INVALIDA: ")); Serial.println(linha); }
      tamanho = 0;
    } else if (tamanho < (int)sizeof(linha) - 1) {
      linha[tamanho++] = c;
    }
  }
}
