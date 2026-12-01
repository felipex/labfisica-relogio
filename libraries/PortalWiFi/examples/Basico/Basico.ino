/*
  PortalWiFi - exemplo basico
  ---------------------------
  1. Grave o sketch e abra o Serial Monitor (115200)
  2. Sem credenciais, a placa abre o portal: no celular, entre na rede
     "meu-esp32" (senha: configurar) e preencha o formulario
  3. Depois de salvar, a placa reinicia e conecta sozinha

  Para reconfigurar: segure o botao BOOT por 3 s, ou digite "config"
  no Serial Monitor.
*/
#include <PortalWiFi.h>

PortalWiFi portal("basico");   // nome da "gaveta" na flash

void setup()
{
  Serial.begin(115200);
  delay(500);

  portal.definirHostnamePadrao("meu-esp32");
  portal.definirSenhaPortal("configurar");   // minimo 8 caracteres
  portal.definirBotao(0);                    // GPIO0 = botao BOOT
  // Para ja vir preenchido com o eduroam:
  // portal.definirRedePadrao("eduroam", TipoRede::Enterprise);

  portal.iniciar();

  if (portal.precisaConfigurar()) {
    portal.executarPortal();   // nao retorna: reinicia ao terminar
  }

  if (portal.conectar()) {
    Serial.print("Conectado! IP: ");
    Serial.println(WiFi.localIP());
    Serial.printf("Tente tambem: ping %s.local\n", portal.hostname().c_str());
  } else {
    Serial.println("Nao conectou. Segure BOOT 3 s ou digite 'config' para reconfigurar.");
  }
}

void loop()
{
  portal.verificarPedido();   // botao BOOT / comando "config"

  static unsigned long ultimo = 0;
  if (millis() - ultimo > 10000) {
    ultimo = millis();
    Serial.printf("Wi-Fi: %s\n", WiFi.status() == WL_CONNECTED ? "conectado" : "desconectado");
  }
}
