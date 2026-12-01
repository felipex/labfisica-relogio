# PortalWiFi

Portal de configuração Wi-Fi para **ESP32**, com suporte a redes domésticas
(WPA2 com senha) e a **eduroam** e outras redes corporativas (WPA2-Enterprise,
com usuário e senha).

- As credenciais ficam gravadas na memória flash (NVS), não no código-fonte.
- O portal funciona numa rede própria, protegida por senha. A página abre sozinha no celular.
- A conexão é testada antes de salvar.
- A lista de redes próximas aparece no formulário. Ao escolher o eduroam, o formulário já pede usuário e senha.
- Nome de host configurável (`labfisica-999`, `labfisica-999.local`).
- Não depende de nenhuma tela. A biblioteca avisa o seu programa quando o estado muda, e você mostra na tela que tiver (VGA, OLED, LCD, Serial).

Requer o **core ESP32 2.0.x** (escrita para a versão 2.0.17). Não precisa de outras bibliotecas.

## Instalação

**Pelo .zip:** na IDE do Arduino, use *Sketch → Incluir Biblioteca → Adicionar biblioteca .ZIP* e escolha `PortalWiFi.zip`.

**Manual:** copie a pasta `PortalWiFi` para `~/Arduino/libraries/` e reinicie a IDE.

Os exemplos aparecem em *Arquivo → Exemplos → PortalWiFi*.

## Uso mínimo

```cpp
#include <PortalWiFi.h>

PortalWiFi portal("meuprojeto");

void setup() {
  Serial.begin(115200);
  portal.definirHostnamePadrao("labfisica-999");
  portal.definirRedePadrao("eduroam", TipoRede::Enterprise);  // opcional
  portal.definirSenhaPortal("minhasenha");                    // mín. 8 caracteres
  portal.iniciar();

  if (portal.precisaConfigurar()) portal.executarPortal();    // não retorna
  portal.conectar();
}

void loop() {
  portal.verificarPedido();   // botão BOOT por 3 s, ou "config" no Serial
}
```

## Como abrir o portal

- **Automaticamente**, quando não há credenciais salvas.
- Segurando o **botão BOOT** (GPIO0) por 3 s com o programa rodando. Use `definirBotao(pino)` para outro pino, ou `definirBotao(-1)` para desativar.
- Digitando **`config`** no Serial Monitor (115200).

No celular: entre na rede com o nome do host, usando a senha do portal, e abra `http://192.168.4.1`.
Na maioria dos celulares, a página abre sozinha.

O portal fecha sozinho depois de 5 minutos sem uso. Para mudar esse tempo, use `definirTempoLimitePortal(ms)`.

## Referência

| Função | O que faz |
|---|---|
| `PortalWiFi(nome)` | `nome` é a "gaveta" na flash, com até 15 caracteres. Projetos com o mesmo nome compartilham as credenciais. |
| `definirHostnamePadrao(h)` | Nome inicial do host. Aceita letras, números e hífen. `_` vira `-`. |
| `definirRedePadrao(ssid, tipo)` | Rede que já vem preenchida no formulário. |
| `definirSenhaPortal(s)` | Senha da rede do portal, com no mínimo 8 caracteres. |
| `definirBotao(pino, ms)` | Botão que abre o portal. Padrão: GPIO0 por 3000 ms. |
| `definirCertificadoCA(pem)` | Certificado CA da rede Enterprise. Opcional, mas mais seguro. |
| `aoMudarEstado(funcao)` | Função chamada quando o portal muda de estado. Útil para desenhar na tela. |
| `iniciar()` | Lê a configuração salva. |
| `precisaConfigurar()` | Devolve `true` se não há credenciais ou se o portal foi pedido. |
| `executarPortal()` | Roda o portal. **Não retorna**: reinicia a placa ao terminar. |
| `conectar(ms)` | Conecta com as credenciais salvas. Devolve `true` se conseguiu. |
| `sincronizarHora(fuso, ms)` | Acerta o relógio pelo NTP (servidores do NTP.br). |
| `desligarWiFi()` | Desconecta e libera a memória do Wi-Fi. |
| `verificarPedido()` | Chame no `loop()`. Devolve `true` enquanto o botão está apertado. |
| `pedirPortalEReiniciar()` | Reinicia direto no portal. |
| `apagarCredenciais()` | Apaga usuário, senha e rede salvos. |
| `config()`, `hostname()`, `estado()`, `textoEstado()`, `detalhe()`, `senhaPortal()`, `enderecoPortal()` | Consultas, úteis para montar a tela do portal. |

## Segurança: o que esta biblioteca protege e o que não protege

- **Protege:** a senha não aparece no código-fonte. Não vai para o git nem para quem recebe o seu projeto.
- **Não protege:** a senha fica na flash **em texto puro**. Quem tiver a placa em mãos consegue lê-la com o `esptool`.
  Para redes institucionais, prefira uma **conta de serviço** fornecida pela TI em vez da sua senha pessoal.
- Para impedir a leitura física, seria preciso ativar a criptografia da flash do ESP32. Essa operação é **irreversível** e não é feita por esta biblioteca.

## Limitações conhecidas

- Durante o teste no portal, o celular pode desconectar por alguns segundos, porque o ESP32 muda de canal. A página volta sozinha.
- O endereço `<host>.local` não funciona em alguns celulares Android e costuma ser bloqueado em redes como o eduroam. O `192.168.4.1` sempre funciona no portal.
- Algumas placas (por exemplo, certas TTGO VGA32) não têm botão BOOT. Nesse caso, ligue um botão entre um pino livre e o GND e use `definirBotao(pino)`.
