# Histórico: do primeiro erro à versão 1.0

Este arquivo conta **como** o projeto chegou à forma atual: os problemas que apareceram, o que
tentamos (inclusive as hipóteses erradas) e o que aprendemos. A ideia é servir de referência para
novos projetos. A versão final está nos READMEs; aqui está o caminho até ela.

Cada fase segue o mesmo formato: **problema → o que tentamos → solução → lição**.

## Linha do tempo

```mermaid
timeline
    title labfisica-relogio, novembro de 2026
    25/11 : Ambiente e upload : Primeiros desenhos : Relógio VGA : eduroam e NTP : Portal e PortalWiFi
    26/11 : Código em módulos : DHT11 no ESP32 : Botão CONFIG
    27/11 : TIMEOUT do DHT11 : Sensores saem do ESP32 : Protótipo com I2C
    30/11 : Serial e Protocolo LAB : ProtocoloLab, testes e documentação
```

```mermaid
flowchart LR
    V1["v0.1<br/>relógio VGA<br/>hora da compilação"] --> V2["v0.2<br/>+ eduroam e NTP<br/>+ portal"]
    V2 --> V3["v0.3<br/>módulos<br/>DHT11 no ESP32"]
    V3 --> V4["v0.4<br/>nós I2C<br/>(descontinuado)"]
    V4 --> V5["v1.0<br/>1 controlador<br/>serial + Protocolo LAB"]
```

---

## Fase 1 — O ambiente

**Problema.** A primeira compilação falhou com:
```
fatal error: freertos/FreeRTOS.h: No such file or directory
```

**Investigação.** A primeira linha do log entregava a causa: `FQBN: arduino:avr:uno`. A IDE estava
compilando para um **Arduino Uno**, e o FabGL depende do FreeRTOS, que só existe no core do ESP32.

**Solução.** Instalar o core do ESP32 e selecionar a placa **ESP32 Dev Module**. Usar o core
**2.0.17**, e não o 3.x, porque o FabGL 1.0.9 não compila no 3.x (as APIs de driver mudaram).

**Lições.**
- **Leia a primeira linha do log.** O FQBN diz para qual placa a IDE está compilando.
- **Fixe as versões desde o início.** "Atualizar tudo" pode quebrar uma biblioteca antiga.

## Fase 2 — A porta que "não existia"

**Problema.** A compilação passou, mas a gravação falhou com:
```
A fatal error occurred: Could not open /dev/ttyACM0, the port doesn't exist
```
Só que a porta existia, aparecia na IDE, e o usuário estava no grupo `dialout`.

**O que tentamos, em ordem:**

| Hipótese | Teste | Resultado |
|---|---|---|
| A placa aparece como `ttyUSB0` | `ls /dev/tty*` | ❌ A porta `ttyACM0` existia. |
| A IDE roda isolada (Flatpak/Snap) e não vê o `/dev` | Rodar o esptool **no terminal** | O terminal gravou. ❌ Mas a IDE era **AppImage**, sem isolamento. **A hipótese estava errada.** |
| Velocidade de 921600 alta demais | Comparar com o comando do terminal (115200) | Inconclusivo |
| A porta cai durante a gravação | `dmesg -w` | ❌ Nenhuma desconexão. O chip USB era um **CH9102** (`1a86:55d4`). |
| **Outro programa segura a porta** | `sudo lsof /dev/ttyACM0` | ✅ **`serial-monitor`**: o Serial Monitor da IDE |

**Solução.** Fechar o Serial Monitor antes de gravar (ou `pkill -f serial-monitor`).

**Lições.**
- **Mensagens de erro podem enganar.** Nessa versão do esptool, "doesn't exist" aparece para **qualquer** falha ao abrir a porta, inclusive quando ela está ocupada.
- **Teste cada hipótese com um experimento antes de agir.** O teste no terminal eliminou a placa e o cabo. O `lsof` achou o culpado em segundos.
- **Abandone rápido a hipótese que o teste derrubou.** A suposição do isolamento custou uma rodada inteira.

## Fase 3 — Primeiros desenhos

**Objetivo.** Aprender o FabGL: formas, fontes e imagens.

- **Formas e fontes** (`ferramentas/HelloWorldFabGL`). Conceitos-chave: o **controlador** gera o sinal, o **canvas** é a folha, a **pen** desenha contornos e texto, o **brush** preenche. A origem `(0,0)` fica no canto superior esquerdo.
- **Imagens PNG/JPG.** O FabGL não decodifica esses formatos. Criamos o `converter_imagem.py`, que transforma a imagem num `.h` no formato **RGBA2222** (1 byte por pixel, 64 cores). Isso exigiu o controlador de 64 cores em **320x200**, porque em 640x480 seriam 300 KB de RAM.
- **Erro de compilação:** `redefinition of 'void setup()'`. A pasta tinha **dois `.ino`**, e a IDE junta todos os `.ino` de uma pasta num programa só.

**Lições.**
- **Um sketch por pasta, e a pasta com o mesmo nome do `.ino`.**
- **Faça o orçamento de memória antes:** largura × altura × bytes por pixel.

## Fase 4 — O relógio

**Decisões de desenho.**
- **Dígitos de 7 segmentos desenhados com retângulos.** As fontes vão até cerca de 24 px, e os retângulos permitem dígitos de 150 px.
- **Prévia simulada no PC**, em Python, antes de gravar. Ela mostrou que os segmentos apagados em azul ("fantasma") atrapalhavam a leitura, e eles passaram a ser pretos.
- **Redesenhar só o que mudou** (minuto, dia), para a imagem não piscar.
- **Hora da compilação** (`__DATE__`, `__TIME__`) como ponto de partida, enquanto não havia rede.

**Problema: os acentos.** "Laboratório de Física" saía com símbolos estranhos. O editor salva em
**UTF-8** (o "ó" ocupa 2 bytes), e as fontes do FabGL usam a tabela **CP437** do PC antigo
(1 byte por letra). A solução foi a função `cp437()`. A CP437 não tem `ã` nem `õ`.

**Lições.**
- **Simule a interface no PC.** É mais rápido que gravar e olhar.
- **Saiba qual codificação de texto a fonte usa.**

## Fase 5 — A rede eduroam

**Problema.** A universidade usa o **eduroam**, uma rede **WPA2-Enterprise** (usuário + senha, e não uma senha única).

**O que fizemos.**
1. Um sketch de diagnóstico (`ferramentas/TesteEduroam`) que mostra cada etapa e **traduz o motivo** de uma falha (código 202 = usuário/senha, 204 = servidor recusou etc.). Funcionou de primeira.
2. NTP com servidores do NTP.br, no fuso UTC−3.

**O conflito de memória.** O VGA 640x480 ocupa cerca de 150 KB de RAM, e o Wi-Fi com WPA2-Enterprise
precisa de bastante também. Os dois juntos não cabem com segurança. Solução: **conectar, acertar a
hora e desligar o Wi-Fi antes de ligar o VGA.** Como o relógio interno erra alguns segundos por dia,
a placa **reinicia às 3h** para ressincronizar.

**Lições.**
- **Escreva um teste de diagnóstico pequeno antes de integrar.**
- **Quando dois recursos disputam a memória, separe os dois no tempo.**

## Fase 6 — Senhas fora do código

**Evolução:**

```mermaid
flowchart LR
    A["senha no .ino"] --> B["credenciais.h<br/>+ .gitignore"]
    B --> C["portal de<br/>configuração"]
    C --> D["biblioteca<br/>PortalWiFi"]
```

- **`credenciais.h` + `.gitignore`:** a senha sai do código principal, mas continua num arquivo.
- **Portal de configuração** (ideia do usuário): o ESP32 cria uma rede própria, e a senha é digitada pelo celular e gravada na flash. A biblioteca mais conhecida (WiFiManager) **não tem campos para WPA2-Enterprise**, então fizemos um portal próprio.
- **Nome de host:** o pedido era `labfisica_999`, mas o `_` **não é permitido** em nomes de host (DNS). Ficou `labfisica-999`, e o portal converte o `_` automaticamente.
- **Biblioteca PortalWiFi:** genérica (eduroam **ou** rede doméstica), sem depender do FabGL. Ela avisa o programa a cada mudança de estado, e cada projeto decide como mostrar.

**Uma discussão de segurança importante.** O portal tira a senha do **código-fonte** (ela não vai
para o git), mas a senha continua **em texto puro na flash**. Impedir a leitura física exigiria a
criptografia da flash do ESP32, que é **irreversível**. A recomendação ficou registrada: em rede
institucional, use uma **conta de serviço**.

**Lições.**
- **Tire os segredos do código desde o primeiro dia.**
- **Seja honesto sobre o que cada medida de segurança protege e o que não protege.**

## Fase 7 — Código em módulos

**Problema.** O sketch passou de 500 linhas, e cada mudança arriscava quebrar outra parte.

**Opções.** Várias abas `.ino` (a IDE junta tudo num arquivo só, então a separação é só visual) ou
**pares `.h`/`.cpp`** (separação real). Escolhemos os pares, cada um num `namespace`.

**Princípio adotado: os módulos não se conhecem.** A tela recebe números e desenha, o sensor só
mede, e o `.ino` liga as partes. A tela guarda os últimos valores recebidos para conseguir
redesenhar tudo sozinha.

**Lição.** **Separe por motivo de mudança**: visual, rede, hora, sensor.

## Fase 8 — A saga do DHT11

**Primeiro plano: o DHT11 direto no ESP32.** As bibliotecas de DHT **desligam as interrupções** por
cerca de 5 ms durante a leitura, e o VGA de 16 cores do FabGL **desenha as linhas numa
interrupção**. Isso poderia fazer a tela piscar. O "plano B" escolhido foi ler o sensor numa
**tarefa do FreeRTOS fixada no outro núcleo** (o módulo `sensor`, com a biblioteca DHTesp).

**A escolha dos pinos.**
- A primeira escolha (GPIO27 para o DHT, depois GPIO26 para o botão) supôs pinos livres **sem confirmar na placa**. O usuário corrigiu: **só 2, 12, 13, 14, 34 e 36 estavam livres.**
- Ao reavaliar, apareceram os **pinos de boot**: o resistor de pull-up do DHT no **GPIO12** impediria o ESP32 de **inicializar**, e no **GPIO2** impediria a **gravação**. O DHT foi para o **13** e o botão para o **14**.

**O TIMEOUT.** O sensor (que funcionava em outra placa) não respondia. Criamos o
`ferramentas/TesteDHT`, que primeiro mede o **nível do pino em repouso**:

| Passo | Observação | Conclusão |
|---|---|---|
| Teste do pino | `sem pull-up: 0/20 em ALTO` | O pino estava **solto**: o resistor e o sensor não chegavam a ele. |
| Inspeção | A **serigrafia de VCC e GND da placa estava invertida** | O sensor esteve alimentado ao contrário. |
| Fios trocados | Continuou o TIMEOUT | Sensor danificado? |
| **Outra placa ESP32** | **Funcionou perfeitamente** | O sensor estava bom. O defeito estava no caminho do pino na placa original. |
| Ajustes no circuito | Funcionou, depois voltou a falhar | Problema intermitente |

Para continuar a investigação, criamos o `ferramentas/TestePino` (teste de saída, entrada e onda
quadrada para osciloscópio).

**Decisão.** Tirar os sensores do ESP32 do monitor. Ele já estava no limite de memória e de pinos, e
seria dedicado à tela e à hora.

**Lições.**
- **Confirme os pinos livres na placa real**, nunca por suposição.
- **Conheça os pinos de boot** (*strapping pins*) da sua placa.
- **Não confie na serigrafia.** Confira VCC e GND com o multímetro antes de ligar.
- **Isole uma variável por vez.** Trocar só a placa resolveu o mistério.
- **Ferramentas de diagnóstico pequenas valem ouro**, e ficaram no repositório.
- **O DHT pode travar**, e só volta a responder depois de ficar sem energia.

## Fase 9 — Arquitetura distribuída

**Objetivo.** Sensores em outras placas (ESP32, ESP8266, Uno, ATtiny85, ATtiny88, a até 1 metro),
enviando os dados para o monitor.

**Opções avaliadas:**

| Meio | Prós | Contras |
|---|---|---|
| Serial (UART) | Simples, quase não usa memória | Um pino por placa: limite de 2 nós |
| **I2C** | **Um barramento para vários nós**, todos os chips suportam | Precisa de conversor de nível com nós de 5 V |
| ESP-NOW | Sem fio | Rádio sempre ligado (memória), só funciona com ESPs |
| Pela rede (MQTT/HTTP) | Qualquer distância | Wi-Fi sempre ligado. O eduroam **isola** os dispositivos uns dos outros. |
| Bluetooth | Sem fio | Ainda mais memória |

**O protótipo com I2C.** O monitor era o mestre e consultava os nós (`0x20` a `0x2F`). Os nós
respondiam com um **pacote binário de 29 bytes** (que cabe no buffer de 32 bytes da biblioteca Wire
do Uno), com nome, até 4 medidas e **CRC-8**. O pacote foi **testado no PC** antes de ir para as
placas. Os bytes eram montados um a um, porque AVR e ESP32 organizam structs na memória de jeitos
diferentes. A tela alternava entre os nós e mostrava o nome de cada um.

**Lição.** **Teste o formato da mensagem no PC antes do hardware.**

## Fase 10 — Simplificar: um controlador, um fio

**Mudança de rumo.** Com **um único controlador**, o I2C passou a ser complexidade desnecessária.
O usuário propôs algo ainda mais simples: **só o RX do ESP32**.

**A busca por um padrão.** Avaliamos Cayenne LPP, SenML, Modbus e NMEA (comparação no
[PROTOCOLO.md](PROTOCOLO.md#padrões-avaliados)). A escolha foi o **envelope do NMEA**
(`$...*CS`, legível e com soma de verificação) com as **unidades do SenML** (`Cel`, `%RH`).

**Decisões desta fase.**
- **Mensagens autodescritivas** (id, unidade, valor): o monitor não precisa saber qual placa está do outro lado.
- **Painéis fixos por unidade:** o mais simples por enquanto.
- **9600 baud e GPIO34** (que só lê, e é tudo o que o RX precisa).
- **Divisor de tensão** 1 kΩ/2 kΩ para o TX de 5 V do Uno. Uma dúvida comum, esclarecida aqui: **o AREF não resolve**, porque ele só muda a referência do `analogRead()`.
- **GND comum** entre as placas, ligado antes do fio de sinal.
- O emissor e o interpretador foram testados juntos no PC: 6 linhas válidas aceitas e 6 defeituosas rejeitadas.

**Lição.** **Comece pelo mais simples que resolve o problema de hoje.** O I2C não foi desperdício:
ficou registrado como caminho para quando houver vários controladores.

## Fase 11 — Organização para publicação

- **Biblioteca ProtocoloLab:** o protocolo, que existia em duas cópias (emissor no Uno, interpretador no ESP32), virou **um código só**, usado pelos dois lados.
- **26 testes automáticos** do protocolo (`make testar`), que rodam no PC.
- **Makefile e `compilar.sh`** com as versões fixadas, e **compilação automática no GitHub**.
- Documentação: READMEs, esquemático, este histórico e o guia de problemas comuns.

---

## Lições para novos projetos

Lista para consultar no início do próximo projeto:

**Ambiente**
- [ ] Confirmar a placa selecionada (a primeira linha do log mostra o FQBN).
- [ ] Fixar as versões do core e das bibliotecas, e anotá-las.
- [ ] Um sketch por pasta, com o nome da pasta igual ao do `.ino`.

**Hardware**
- [ ] Levantar quais pinos estão **realmente** livres na placa real.
- [ ] Marcar os pinos de boot e o que não pode ser ligado neles.
- [ ] Conferir VCC e GND com o multímetro, sem confiar na serigrafia.
- [ ] Conferir os níveis de tensão entre placas (5 V × 3,3 V) e ligar o GND comum.

**Software**
- [ ] Fazer o orçamento de memória antes de escolher resolução, Wi-Fi etc.
- [ ] Tirar os segredos do código desde o primeiro commit.
- [ ] Dividir em módulos que não se conhecem, com um ponto central que os liga.
- [ ] Escrever o protocolo (o contrato) antes de programar as placas.
- [ ] Testar no PC tudo o que não depende de hardware.

**Depuração**
- [ ] Desconfiar da mensagem de erro e confirmar com um experimento.
- [ ] Mudar uma variável por vez.
- [ ] Escrever sketches de diagnóstico pequenos e guardá-los.
- [ ] Registrar as hipóteses erradas: elas também ensinam.

## Hipóteses erradas, e o que ensinaram

| Hipótese | Por que estava errada | Lição |
|---|---|---|
| A IDE estava isolada (Flatpak/Snap) | Era AppImage. O culpado era o Serial Monitor segurando a porta. | Testar antes de concluir |
| Os GPIOs 27 e 26 estavam livres | Na placa real, só 2, 12, 13, 14, 34 e 36 estavam livres | Confirmar no hardware |
| O DHT11 estava com defeito | Funcionou noutra placa: o defeito era da placa original | Trocar uma peça por vez |
| O I2C seria necessário | Com um controlador só, um fio serial basta | Resolver o problema de hoje |
