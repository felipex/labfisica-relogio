/*
  PortalWiFi - acertar a hora e desligar o Wi-Fi
  ----------------------------------------------
  Padrao util quando o projeto so precisa da internet para acertar o
  relogio (e precisa da memoria para outra coisa, como um display VGA).

  Tambem mostra como acompanhar o portal pelo aoMudarEstado():
  aqui apenas no Serial, mas pode ser qualquer tela.
*/
#include <PortalWiFi.h>
#include <time.h>

PortalWiFi portal("horantp");

const long FUSO = -3 * 3600;   // UTC-3 (Ceara, sem horario de verao)

void mostrarPortal()
{
  Serial.println("------------------------------");
  Serial.printf("Rede do portal: %s  (senha: %s)\n", portal.hostname().c_str(), portal.senhaPortal());
  Serial.printf("Endereco: http://%s\n", portal.enderecoPortal());
  Serial.printf("Situacao: %s %s\n", portal.textoEstado(), portal.detalhe().c_str());
  Serial.println("------------------------------");
}

void setup()
{
  Serial.begin(115200);
  delay(500);

  portal.definirHostnamePadrao("relogio-ntp");
  portal.definirRedePadrao("eduroam", TipoRede::Enterprise);
  portal.definirSenhaPortal("configurar");
  portal.aoMudarEstado(mostrarPortal);
  portal.iniciar();

  if (portal.precisaConfigurar()) {
    portal.executarPortal();
  }

  bool horaOk = portal.conectar() && portal.sincronizarHora(FUSO);
  portal.desligarWiFi();   // libera ~50 KB de memoria

  Serial.println(horaOk ? "Hora acertada pela rede." : "Sem hora da rede.");
}

void loop()
{
  portal.verificarPedido();

  static time_t ultimo = 0;
  time_t agora = time(nullptr);
  if (agora != ultimo && agora % 5 == 0) {
    ultimo = agora;
    struct tm t;
    localtime_r(&agora, &t);
    Serial.println(&t, "%d/%m/%Y %H:%M:%S");
  }
  delay(50);
}
