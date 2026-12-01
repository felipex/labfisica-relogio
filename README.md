# labfisica-relogio

Relógio de parede para laboratório, com **temperatura e umidade**, exibido num **monitor VGA**
por um ESP32. A hora vem da internet (rede **eduroam**) e as medidas chegam de uma segunda placa
(hoje um **Arduino Uno** com DHT11) por **um único fio serial**, num protocolo de texto próprio,
simples e documentado.

<p align="center">
  <img src="docs/img/tela.png" alt="Prévia da tela: hora em 7 segmentos, data, temperatura e umidade" width="640">
  <br><em>Prévia da tela (imagem simulada no computador)</em>
</p>

## Sumário

- [O que o projeto faz](#o-que-o-projeto-faz)
- [Arquitetura](#arquitetura)
- [Material](#material)
- [Esquemático e pinos](#esquemático-e-pinos)
- [Início rápido](#início-rápido)
- [Estrutura do repositório](#estrutura-do-repositório)
- [Bibliotecas e versões](#bibliotecas-e-versões)
- [Decisões principais](#decisões-principais)
- [Testes](#testes)
- [Segurança e limitações](#segurança-e-limitações)
- [Próximos passos](#próximos-passos)
- [Documentação](#documentação)
- [Licença e créditos](#licença-e-créditos)

## O que o projeto faz

- Mostra **hora, minuto e segundos** em dígitos grandes de 7 segmentos, além da **data por extenso**.
- Acerta a hora pela internet (**NTP**) ao ligar e uma vez por dia. Funciona na rede **eduroam** (WPA2-Enterprise).
- Mostra **temperatura e umidade** recebidas de um controlador externo, com o **nome** desse controlador no canto da tela.
- Avisa quando os dados param de chegar ("sem dados") ou quando o sensor falha.
- Tem um **portal de configuração pelo celular**: segure o botão CONFIG por 1 s e informe rede, usuário e senha. **Nenhuma senha fica no código-fonte.**
- O controlador pode ser **qualquer placa** (Uno, ESP32, ESP8266, STM32...), desde que fale o [Protocolo LAB v1](PROTOCOLO.md).

## Arquitetura

```mermaid
flowchart LR
    S["DHT11<br/>sensor"] -->|D2| U["Arduino Uno<br/>controlador"]
    U -->|"TX, 9600 baud<br/>$LAB,1,...*CS"| D{{"divisor<br/>5 V para 3,3 V"}}
    D -->|GPIO34| E["ESP32 TTGO VGA32<br/>monitor"]
    E -->|VGA| M["Monitor"]
    N(("Internet<br/>NTP")) -.->|"eduroam, só no boot"| E
    B["Botão CONFIG"] -->|GPIO14| E
    C["Celular"] -.->|"portal de configuração"| E
```

Cada placa tem um papel bem definido:

| Placa | Papel | Não faz |
|---|---|---|
| **ESP32 TTGO VGA32** (monitor) | Tela VGA, hora pela rede, portal de configuração, recebe e mostra as mensagens | Não lê sensores e não sabe qual placa está do outro lado |
| **Arduino Uno** (controlador) | Lê os sensores e envia uma linha de texto a cada 2 s | Não sabe que existe uma tela |

O que liga os dois é o **[Protocolo LAB v1](PROTOCOLO.md)**:

```
$LAB,1,Bancada1,42,t1:Cel:23.5,u1:%RH:61*46
```

## Material

| Qtd. | Item | Observação |
|---|---|---|
| 1 | ESP32 **TTGO VGA32** (ou ESP32 + conector VGA com resistores) | monitor |
| 1 | **Arduino Uno** | controlador |
| 1 | Sensor **DHT11** (4 pinos) + resistor de **10 kΩ** | no módulo de 3 pinos o resistor já vem incluído |
| 1 | Resistor de **1 kΩ** e um de **2 kΩ** | divisor de tensão do fio serial (2 kΩ = dois de 1 kΩ em série) |
| 1 | Botão de pressão (push-button) | botão CONFIG |
| 1 | Monitor com entrada VGA | |
| – | Jumpers e protoboard | |

## Esquemático e pinos

<p align="center">
  <img src="docs/img/esquematico.svg" alt="Esquemático de ligação" width="900">
</p>

| Ligação | De | Para | Detalhe |
|---|---|---|---|
| Sensor | DHT11 pino 2 (DATA) | Uno **D2** | 10 kΩ entre D2 e 5 V |
| Serial | Uno **D1 (TX)** | ESP32 **GPIO34** | por um divisor 1 kΩ / 2 kΩ (5 V → 3,3 V) |
| Referência | Uno **GND** | ESP32 **GND** | **obrigatório** |
| Botão | ESP32 **GPIO14** | GND | sem resistor (pull-up interno) |

Os detalhes de cada placa estão nos READMEs do [monitor](monitor-esp32/README.md#pinos) e do
[controlador](controlador-uno/README.md#ligações).

## Início rápido

### Com o `make` (arduino-cli)

Você precisa do [arduino-cli](https://arduino.github.io/arduino-cli/) instalado.

```bash
make preparar                                  # uma vez: cores e bibliotecas nas versões certas
make                                           # compila monitor (ESP32) e controlador (Uno)
make gravar-controlador PORTA=/dev/ttyUSB0
make gravar-monitor     PORTA=/dev/ttyACM0
make serial-controlador PORTA=/dev/ttyUSB0     # confira as linhas $LAB a 9600 baud
```

Sem o `make`, os mesmos comandos funcionam com `./scripts/compilar.sh` (por exemplo,
`./scripts/compilar.sh gravar-monitor /dev/ttyACM0`). Para ver todos: `make ajuda`.

### Com a IDE do Arduino

1. Copie `libraries/PortalWiFi` e `libraries/ProtocoloLab` para `~/Arduino/libraries/`.
2. Instale as bibliotecas da [tabela abaixo](#bibliotecas-e-versões) pelo Gerenciador de Bibliotecas.
3. Abra `monitor-esp32/RelogioClima/RelogioClima.ino`. Selecione a placa **ESP32 Dev Module**, o esquema de partição **Huge APP**, e grave.
4. Abra `controlador-uno/ControladorUno/ControladorUno.ino`. Selecione a placa **Arduino Uno** e grave.

### Primeira vez ligado

Sem credenciais salvas, o monitor abre o **portal de configuração**. No celular, entre na rede
**`labfisica-999`** (senha **`fisica2026`**; troque no `config.h`) e preencha o formulário.
O passo a passo completo está no [README do monitor](monitor-esp32/README.md#portal-de-configuração).

## Estrutura do repositório

```
labfisica-relogio/
├── README.md                ← este arquivo
├── PROTOCOLO.md             ← especificação do Protocolo LAB v1
├── HISTORICO.md             ← como chegamos até aqui (decisões, erros e lições)
├── CHANGELOG.md             ← versões
├── Makefile                 ← compilar, gravar e testar
├── scripts/compilar.sh      ← o mesmo, para quem não usa make
├── monitor-esp32/           ← ESP32: sketch RelogioClima + README
├── controlador-uno/         ← Uno: sketch ControladorUno + README
├── libraries/
│   ├── PortalWiFi/          ← portal Wi-Fi com suporte a eduroam (nossa)
│   └── ProtocoloLab/        ← emissor e interpretador do protocolo (nossa)
├── ferramentas/             ← sketches de diagnóstico e primeiros exemplos
├── testes/                  ← teste do protocolo que roda no PC
├── docs/                    ← imagens e problemas comuns
└── .github/workflows/       ← compilação automática no GitHub
```

## Bibliotecas e versões

As versões estão **fixadas** no `Makefile` e no `scripts/compilar.sh`. São as versões com que o projeto foi desenvolvido.

| Biblioteca / plataforma | Versão | Usada em | Por que esta versão |
|---|---|---|---|
| Core **esp32** (Espressif) | **2.0.17** | monitor | O FabGL 1.0.9 **não compila no core 3.x**, porque as APIs de driver mudaram |
| Core **arduino:avr** | 1.8.8 | controlador | Atual na época |
| **FabGL** | 1.0.9 | monitor, ferramentas | VGA, canvas e fontes. É a última versão publicada |
| **PortalWiFi** | 1.0.0 | monitor | Nossa: portal de configuração (eduroam e redes domésticas) |
| **ProtocoloLab** | 1.0.0 | monitor e controlador | Nossa: o mesmo código do protocolo nos dois lados |
| **DHT sensor library** (Adafruit) | 1.4.7 | controlador | A biblioteca de DHT mais usada no Uno |
| **Adafruit Unified Sensor** | 1.1.15 | controlador | Dependência da biblioteca acima |
| **DHT sensor library for ESPx** | 1.19 | ferramentas (TesteDHT) | Só para o diagnóstico do DHT direto no ESP32 |
| WiFi, WebServer, DNSServer, ESPmDNS, Preferences | do core | PortalWiFi | Já vêm com o core ESP32 |

## Decisões principais

Cada decisão tem o motivo detalhado nos READMEs de cada placa e a história completa no [HISTORICO.md](HISTORICO.md).

| Decisão | Por quê |
|---|---|
| **Sensores fora do ESP32**, numa placa separada | O ESP32 do monitor já está no limite de **memória** (VGA) e de **pinos livres**. Os sensores ficam numa placa trocável. |
| **Serial num sentido só** (1 fio + GND) | Com um controlador só, é o mais simples. Usa o GPIO34, que só funciona como entrada, e é isso que a recepção precisa. |
| **Protocolo de texto estilo NMEA, com unidades SenML** | Legível no Serial Monitor, fácil de montar em qualquer placa, com soma de verificação. As unidades seguem um padrão (RFC 8428), em vez de códigos inventados. |
| **Mensagens autodescritivas** (id, unidade, valor) | O monitor não precisa ser reprogramado quando o controlador muda. |
| **Wi-Fi só no boot, desligado antes do VGA** | O VGA 640x480 e o Wi-Fi com WPA2-Enterprise **não cabem juntos** na RAM. |
| **Portal de configuração** em vez de senha no código | A senha não vai para o git e pode ser trocada sem recompilar. |
| **Código em módulos** (`rede`, `hora`, `tela`, `receptor`) | Cada parte muda por um motivo diferente, e trocar uma não quebra as outras. |
| **Bibliotecas próprias** (PortalWiFi, ProtocoloLab) | Reaproveitáveis em outros projetos e testáveis isoladamente. |

## Testes

```bash
make testar
```

Compila no PC (precisa só do `g++`) e confere que o **emissor** do controlador e o **interpretador**
do monitor concordam. Também verifica que linhas defeituosas são rejeitadas: soma errada, versão
diferente, campos faltando etc. A cada envio ao GitHub, o [workflow](.github/workflows/compilar.yml)
roda esses testes e compila os sketches.

## Segurança e limitações

- **A senha do Wi-Fi fica gravada na flash do ESP32 em texto puro.** Ela não aparece no código, mas quem tiver a placa em mãos consegue lê-la com o `esptool`. Em rede institucional, prefira uma **conta de serviço** fornecida pela TI em vez da sua senha pessoal.
- A rede do portal é protegida por senha, mas a página é HTTP (sem criptografia). Ela só fica no ar durante a configuração e fecha sozinha depois de 5 minutos sem uso.
- O relógio interno do ESP32 erra alguns segundos por dia. Por isso a placa reinicia às 3h para ressincronizar. Sem rede, ela usa a hora da compilação (e avisa na tela).
- Na versão 1, a tela mostra apenas **uma** temperatura e **uma** umidade. Outras unidades são recebidas e ignoradas.

## Próximos passos

- [ ] Mostrar outras grandezas (luz, pressão) numa linha extra ou em painéis genéricos.
- [ ] Vários controladores (o I2C já foi prototipado; veja o [histórico](HISTORICO.md#fase-9--arquitetura-distribuída)).
- [ ] Módulo RTC **DS3231**, para a hora ficar certa mesmo sem rede (o FabGL já tem o driver).
- [ ] Enviar as medidas para a internet (as unidades SenML facilitam isso).
- [ ] Fotos da montagem real em `docs/img/`.

## Documentação

| Documento | Conteúdo |
|---|---|
| [monitor-esp32/README.md](monitor-esp32/README.md) | ESP32: pinos, módulos, inicialização, portal, tela, configuração, decisões |
| [controlador-uno/README.md](controlador-uno/README.md) | Uno: ligações, protocolo, como testar, como portar para outra placa |
| [PROTOCOLO.md](PROTOCOLO.md) | Especificação do Protocolo LAB v1 |
| [HISTORICO.md](HISTORICO.md) | A jornada: problemas, tentativas, erros e lições |
| [docs/problemas-comuns.md](docs/problemas-comuns.md) | Sintoma → causa → solução |
| [libraries/PortalWiFi/README.md](libraries/PortalWiFi/README.md) | Referência da biblioteca PortalWiFi |
| [libraries/ProtocoloLab/README.md](libraries/ProtocoloLab/README.md) | Referência da biblioteca ProtocoloLab |
| [ferramentas/README.md](ferramentas/README.md) | Sketches de diagnóstico |

## Licença e créditos

Distribuído sob a licença **MIT**: veja [LICENSE](LICENSE).

Desenvolvido por **Felipe**, no **Laboratório de Física da UFCA**.
Usa o [FabGL](https://github.com/fdivitto/FabGL), de Fabrizio Di Vittorio, e as bibliotecas de sensores da [Adafruit](https://github.com/adafruit/DHT-sensor-library).
