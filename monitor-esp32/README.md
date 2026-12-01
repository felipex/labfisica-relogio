# Monitor: ESP32 TTGO VGA32

O ESP32 desenha a tela no monitor VGA, acerta a hora pela internet e mostra as medidas que chegam
do controlador pela serial. Ele **não lê sensores** e **não sabe qual placa está do outro lado**:
mostra o que as mensagens do [Protocolo LAB v1](../PROTOCOLO.md) descrevem.

<p align="center"><img src="../docs/img/tela.png" alt="Prévia da tela" width="560"></p>

## Sumário

- [Pinos](#pinos)
- [Ligações](#ligações)
- [Organização do código](#organização-do-código)
- [Inicialização](#inicialização)
- [Portal de configuração](#portal-de-configuração)
- [Recepção das mensagens](#recepção-das-mensagens)
- [A tela](#a-tela)
- [Ajustes (config.h)](#ajustes-configh)
- [Compilar e gravar](#compilar-e-gravar)
- [Decisões e motivos](#decisões-e-motivos)
- [Bibliotecas](#bibliotecas)
- [Problemas comuns](#problemas-comuns)

## Pinos

Na TTGO VGA32, quase todos os pinos já estão ocupados. **Só 2, 12, 13, 14, 34 e 36 estão livres**
(confirmados na placa real).

| GPIO | Uso | Observação |
|---|---|---|
| 22, 21 | VGA: vermelho | FabGL, 2 bits por cor |
| 19, 18 | VGA: verde | |
| 5, 4 | VGA: azul | |
| 23, 15 | VGA: HSync, VSync | |
| **34** | **RX do controlador** (UART2) | só entrada, que é tudo o que a recepção precisa |
| **14** | **Botão CONFIG** | pull-up interno, sem resistor externo |
| 13 | livre | entrada e saída, sem função no boot |
| 36 | livre | só entrada, sem pull-up interno |
| 2 | livre, **com cuidado** | pino de boot: nível alto ao ligar impede a gravação |
| 12 | livre, **com cuidado** | pino de boot: nível alto ao ligar impede o **boot** (o chip passa a usar a tensão errada da flash) |

> **Por que não usar o 2 e o 12 para qualquer coisa?** O ESP32 lê esses pinos no instante em que
> liga para decidir como inicializar. Um sensor ou resistor de pull-up que deixe o pino em nível
> alto nesse instante impede a gravação (no 2) ou o boot (no 12). Botões que vão ao GND, com o
> pull-up **interno**, são seguros.

## Ligações

```
Controlador (TX) ──[ 1 kΩ ]──┬── GPIO34      (divisor só se o controlador for de 5 V)
                             │
                           [ 2 kΩ ]
                             │
Controlador GND ─────────────┴── GND         (GND comum: obrigatório)

Botão CONFIG:   GPIO14 ──┤ botão ├── GND     (sem resistor)
```

O esquemático completo, com as duas placas, está em [docs/img/esquematico.svg](../docs/img/esquematico.svg).

## Organização do código

O sketch é dividido em módulos (pares `.h`/`.cpp`), cada um num `namespace`. O `.ino` só liga as partes.

```mermaid
flowchart TD
    INO["RelogioClima.ino<br/>setup e loop: liga as partes"] --> REDE[rede]
    INO --> HORA[hora]
    INO --> TELA[tela]
    INO --> REC[receptor]
    TELA --> SEG[display7seg]
    REDE --> PW[("PortalWiFi")]
    REC --> PL[("ProtocoloLab")]
    TELA --> FAB[("FabGL")]
    SEG --> FAB
    CFG["config.h<br/>todos os ajustes"] -.-> REDE & HORA & REC & TELA
```

| Arquivo | Responsabilidade |
|---|---|
| `RelogioClima.ino` | Ordem de inicialização e o `loop()`. Traduz os dados de um módulo para outro. |
| `config.h` | **Todos os ajustes**: rede, fuso, pinos, tempos, modo demo |
| `rede.h/.cpp` | Wi-Fi e portal de configuração (esconde a PortalWiFi do resto do programa) |
| `hora.h/.cpp` | NTP, hora da compilação como reserva, reinício diário |
| `tela.h/.cpp` | Tudo o que aparece no monitor. As cores e posições ficam no topo do arquivo. |
| `display7seg.h/.cpp` | Dígitos de 7 segmentos desenhados com retângulos, reaproveitáveis |
| `receptor.h/.cpp` | Lê a UART2, confere as mensagens e escolhe a temperatura e a umidade |

Regra que vale para todos: **os módulos não se conhecem.** A tela recebe números e desenha, sem
saber de onde eles vieram. O receptor entrega dados, sem saber que existe uma tela. Trocar o VGA
por um OLED, ou a serial por outro meio, mexe num módulo só.

## Inicialização

A ordem importa por causa da memória: o Wi-Fi é usado e **desligado antes** de o VGA ser ligado.

```mermaid
flowchart TD
    A([Liga a placa]) --> B{"Precisa configurar?<br/>sem credenciais ou<br/>botão CONFIG pedido"}
    B -- sim --> P["Portal de configuração<br/>VGA 320x200 + rede própria"]
    P --> R([Reinicia])
    B -- não --> C[Conecta à rede salva]
    C --> D{"Conectou e o<br/>NTP respondeu?"}
    D -- sim --> H[Hora da rede]
    D -- não --> K["Hora da compilação<br/>aviso vermelho na tela"]
    H --> W[Desliga o Wi-Fi]
    K --> W
    W --> V[Liga o VGA 640x480]
    V --> T["Inicia o receptor<br/>tarefa no núcleo 0"]
    T --> L[["loop: relógio, dados, botão"]]
```

## Portal de configuração

**Como abrir:**
- automaticamente, quando não há credenciais salvas;
- segurando o **botão CONFIG** (GPIO14) por **1 s** com o relógio funcionando;
- digitando `config` no Serial Monitor (115200 baud).

**Passo a passo:**
1. A tela muda para **MODO CONFIGURACAO** e mostra a rede e a senha.
2. No celular, entre na rede **`labfisica-999`** com a senha **`fisica2026`**. Os dois estão no `config.h`.
3. A página normalmente abre sozinha. Se não abrir, acesse `http://192.168.4.1`.
4. Escolha o tipo de rede (**Doméstica** ou **Corporativa / eduroam**), a rede, o usuário e a senha, e toque em **Testar e salvar**.
5. O ESP32 testa a conexão, salva na flash e reinicia já com a hora certa.

```mermaid
sequenceDiagram
    actor P as Pessoa
    participant E as ESP32
    participant C as Celular
    participant R as eduroam
    P->>E: segura o botão CONFIG por 1 s
    E->>E: grava a marca "portal" na flash e reinicia
    E->>E: VGA 320x200 e rede "labfisica-999"
    C->>E: conecta e abre http://192.168.4.1
    E-->>C: formulário com as redes próximas
    C->>E: tipo, rede, usuário e senha
    E->>R: testa a conexão
    R-->>E: conectou
    E->>E: salva na flash (NVS) e reinicia
```

Detalhes:
- A senha salva **nunca** é mostrada de volta. No formulário, o campo de senha vazio significa "manter a senha salva".
- O portal fecha sozinho depois de **5 minutos** sem uso.
- Durante o teste, o celular pode desconectar por alguns segundos, porque o ESP32 muda de canal. O resultado também aparece na tela do monitor.
- A opção **Salvar sem testar** serve para configurar longe da rede (em casa, por exemplo).

## Recepção das mensagens

O módulo `receptor` lê a UART2 (GPIO34, **9600 baud, 8N1**) numa tarefa do FreeRTOS no **núcleo 0**,
longe do núcleo que gera o sinal VGA. Cada linha que começa com `$` é conferida pela biblioteca
**ProtocoloLab**: moldura, soma de verificação, versão e campos. Linhas que não começam com `$`
(como as de depuração, que começam com `#`) são ignoradas.

**Painéis fixos (versão 1):** a primeira medida com unidade `Cel` vai para o painel TEMPERATURA,
e a primeira com `%RH` vai para o painel UMIDADE. Outras unidades são recebidas e ignoradas.

```mermaid
stateDiagram-v2
    [*] --> Aguardando: liga
    Aguardando --> Online: linha válida
    Online --> Online: linha válida com contador novo
    Online --> SemDados: 10 s sem contador novo
    SemDados --> Online: linha válida
    note right of Aguardando: "aguardando o controlador..."
    note right of SemDados: "sem dados do controlador" e valores em --
```

Se uma medida chega **vazia** (`t1:Cel:`), o controlador está avisando que o sensor falhou: o painel
mostra `--` e a mensagem "falha no sensor". Linhas rejeitadas aparecem no Serial Monitor como
`[receptor] linha descartada: ...`.

## A tela

VGA **640x480**, 16 cores. Regiões e coordenadas (definidas no topo do `tela.cpp`):

```
 0 ┌──────────────────────────────────────────────────────────────┐
   │ Laboratório de Física - UFCA          labfisica-999 | sinc.  │  barra de título (y 0–39)
40 ├──────────────────────────────────────────────────────────────┤
   │                                                  Bancada1    │  nome do controlador (y 46)
70 │     ██  ██      ██  ██                                       │
   │     ██  ██  ▪   ██  ██   ▪▪                                  │  HH:MM (80x150 px) + segundos
220│                                                              │
238│              Quarta-feira, 25/11/2026                        │  data
282├──────────────────────────────────────────────────────────────┤
295│ ┌─ TEMPERATURA ──────────┐   ┌─ UMIDADE ──────────────────┐  │
   │ │ [termôm.]  24.8 °C     │   │ [gota]   61 %              │  │  painéis
   │ │                        │   │          [barra ======   ] │  │
   │ │ aviso                  │   │ aviso                      │  │
470│ └────────────────────────┘   └────────────────────────────┘  │
480└──────────────────────────────────────────────────────────────┘
```

- Os dígitos de **hora e minuto** só são redesenhados quando o minuto muda, e a **data** quando o dia muda. Os segundos e os dois pontos piscando são atualizados a cada segundo. Assim a imagem não pisca.
- No canto direito da barra, em ciano, aparece `labfisica-999 | sinc. 27/11 14:30` (a hora veio da rede). Em vermelho, `SEM REDE: aperte o botao CONFIG`.
- Acentos: as fontes do FabGL usam a tabela **CP437**, e não UTF-8. A função `cp437()` converte o texto. A CP437 não tem `ã`/`õ` nem maiúsculas acentuadas (exceto `É` e `Ç`).

## Ajustes (config.h)

| Constante | Padrão | Significado |
|---|---|---|
| `NOME_PROJETO` | `"relogio"` | "Gaveta" na flash onde ficam as credenciais |
| `HOSTNAME_PADRAO` | `"labfisica-999"` | Nome da placa na rede e da rede do portal (letras, números e hífen) |
| `SENHA_PORTAL` | `"fisica2026"` | Senha da rede do portal (mínimo 8 caracteres). **Troque.** |
| `REDE_PADRAO` | `"eduroam"` | Rede que já vem preenchida no formulário |
| `PINO_BOTAO_CONFIG` | `14` | Botão CONFIG |
| `TEMPO_BOTAO_CONFIG_MS` | `1000` | Quanto tempo segurar o botão |
| `FUSO_SEGUNDOS` / `FUSO_TZ` | UTC−3 | Fuso do Ceará, sem horário de verão |
| `REINICIAR_AS` | `3` | Hora do reinício diário (−1 = nunca) |
| `PINO_RX_CONTROLADOR` | `34` | Pino que recebe as mensagens |
| `BAUD_CONTROLADOR` | `9600` | Velocidade da serial |
| `TEMPO_SEM_DADOS_MS` | `10000` | Sem contador novo por este tempo → "sem dados" |
| `RECEPTOR_NUCLEO` | `0` | Núcleo da tarefa de recepção |
| `MODO_DEMO` | `0` | `1` = mensagens simuladas, para testar a tela sem o controlador |

## Compilar e gravar

```bash
make monitor                              # compila
make gravar-monitor PORTA=/dev/ttyACM0    # compila e grava
make serial-monitor PORTA=/dev/ttyACM0    # mensagens de depuração a 115200
```

Na IDE do Arduino: placa **ESP32 Dev Module**, esquema de partição **Huge APP (3MB No OTA/1MB SPIFFS)**,
core **esp32 2.0.17**. As bibliotecas PortalWiFi e ProtocoloLab precisam estar em `~/Arduino/libraries/`.

> **Antes de cada gravação, feche o Serial Monitor.** Ele segura a porta, e o esptool mostra o
> erro enganoso `Could not open /dev/ttyACM0, the port doesn't exist`.

## Decisões e motivos

| Decisão | Motivo | Alternativa descartada |
|---|---|---|
| **Core esp32 2.0.17** | O FabGL 1.0.9 não compila no 3.x | core 3.x |
| **VGA16Controller, 640x480, 16 cores** | Usa cerca de 150 KB de RAM e deixa memória para o resto. 16 cores bastam para o relógio. | 64 cores em 640x480 (precisaria de cerca de 300 KB) |
| **Wi-Fi só no boot, desligado antes do VGA** | VGA e Wi-Fi com WPA2-Enterprise juntos não cabem na RAM | Wi-Fi sempre ligado |
| **Portal em 320x200** | Durante a configuração, o Wi-Fi precisa estar ligado, então o VGA usa menos memória | 640x480 no portal |
| **Reinício diário às 3h** | O jeito mais simples e seguro de ressincronizar sem religar o Wi-Fi com o VGA ativo | NTP com o VGA ligado (risco de memória) |
| **Hora da compilação como reserva** | O relógio funciona mesmo sem rede, e a tela avisa | Relógio parado até conectar |
| **Receptor numa tarefa no núcleo 0** | O `loop()` nunca espera pela serial, e a interrupção da UART fica longe do VGA | Ler a serial no `loop()` |
| **Botão por polling, segurando 1 s** | O `loop()` passa a cada 20 ms. Segurar por 1 s já resolve o *bounce* e toques acidentais. | Interrupção (exigiria tratar o bounce) |
| **Botão no GPIO14** | Livre, aceita pull-up interno e não é pino de boot | GPIO12 (pino de boot) ou 34/36 (exigiriam resistor) |
| **RX no GPIO34** | Só funciona como entrada, que é tudo o que o RX precisa, e preserva os pinos de entrada e saída | Pinos de entrada e saída, mais escassos |
| **Dígitos de 7 segmentos com retângulos** | As fontes do FabGL vão até cerca de 24 px. Os retângulos permitem dígitos de 150 px e são um bom exercício de desenho. | Fonte ampliada |
| **Conversão para CP437** | As fontes do FabGL usam a tabela do PC antigo, não UTF-8 | Escrever sem acentos |
| **Mensagens autodescritivas + painéis por unidade** | Trocar o controlador não exige mexer no monitor | Posições fixas na mensagem |
| **Módulos com `namespace`** | Separação real (o que é interno fica escondido), e cada parte muda por um motivo | Várias abas `.ino` (tudo vira um arquivo só) |

## Bibliotecas

| Biblioteca | Versão | Para quê |
|---|---|---|
| FabGL | 1.0.9 | VGA, canvas, fontes |
| PortalWiFi | 1.0.0 (nossa) | Portal de configuração e conexão (eduroam ou rede doméstica) |
| ProtocoloLab | 1.0.0 (nossa) | Conferir e interpretar as mensagens |
| WiFi, WebServer, DNSServer, ESPmDNS, Preferences | do core 2.0.17 | Usadas pela PortalWiFi |

## Problemas comuns

O guia completo está em [docs/problemas-comuns.md](../docs/problemas-comuns.md). Os mais frequentes no monitor:

| Sintoma | Causa provável |
|---|---|
| `fatal error: freertos/FreeRTOS.h` | Placa errada selecionada (por exemplo, Arduino Uno) |
| `Could not open /dev/ttyACM0, the port doesn't exist` | **O Serial Monitor está segurando a porta.** Confira com `sudo lsof /dev/ttyACM0`. |
| `redefinition of 'void setup()'` | Dois arquivos `.ino` na mesma pasta |
| Acentos viram símbolos estranhos | O texto não passou pela `cp437()` |
| Tela mostra "aguardando o controlador..." | GND não ligado, fio fora do GPIO34, divisor errado ou velocidade diferente de 9600 |
| `SEM REDE` em vermelho | Credenciais erradas, porta do NTP bloqueada ou eduroam fora do alcance |
