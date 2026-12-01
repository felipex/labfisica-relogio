# Controlador: Arduino Uno

O Uno lê o sensor DHT11 e, a cada 2 segundos, envia uma linha de texto pelo pino TX no
[Protocolo LAB v1](../PROTOCOLO.md). Ele não sabe que existe uma tela: só descreve o que mediu.
Qualquer outra placa que envie as mesmas linhas pode substituí-lo (veja
[Usar outra placa](#usar-outra-placa)).

```
$LAB,1,Bancada1,42,t1:Cel:23.5,u1:%RH:61*46
```

## Sumário

- [Ligações](#ligações)
- [O que o sketch faz](#o-que-o-sketch-faz)
- [Testar o Uno sozinho](#testar-o-uno-sozinho)
- [Ajustes](#ajustes)
- [Compilar e gravar](#compilar-e-gravar)
- [Usar outra placa](#usar-outra-placa)
- [Decisões e motivos](#decisões-e-motivos)
- [Quando o DHT11 não responde (TIMEOUT)](#quando-o-dht11-não-responde-timeout)
- [Bibliotecas](#bibliotecas)

## Ligações

| Pino do Uno | Liga em | Observação |
|---|---|---|
| **5V** | DHT11 pino 1 (VCC) | |
| **D2** | DHT11 pino 2 (DATA) | resistor de **10 kΩ** entre D2 e 5V |
| **GND** | DHT11 pino 4 (GND) | o pino 3 do DHT11 não é ligado |
| **D1 (TX)** | divisor → ESP32 GPIO34 | 1 kΩ em série, 2 kΩ para o GND |
| **GND** | ESP32 GND | **obrigatório**: é a referência do sinal |

### DHT11 (sensor de 4 pinos)

```
      ┌─────────────┐
      │  ░░░░░░░░░  │   ← grade virada para você
      │  ░░░░░░░░░  │
      │  ░ DHT11 ░  │
      └─┬───┬───┬───┬┘
        1   2   3   4
       VCC DATA NC GND
```

> **A ordem só vale olhando de frente**, com a grade virada para você. Olhando por trás, ela se
> inverte. Com VCC e GND trocados, o sensor esquenta e pode queimar. Se for um **módulo de 3
> pinos**, siga as marcações da plaquinha, que já tem o resistor de 10 kΩ, mas **confira com o
> multímetro**: já encontramos uma placa com a serigrafia de VCC e GND invertida.

### Divisor de tensão no fio serial

O Uno trabalha com **5 V** e o ESP32 com **3,3 V**. O ESP32 não tolera 5 V nos pinos.

```
Uno TX (D1) ──[ R1 = 1 kΩ ]──┬── ESP32 GPIO34
                             │
                           [ R2 = 2 kΩ ]
                             │
Uno GND ─────────────────────┴── ESP32 GND

Vsaída = 5 V × R2 / (R1 + R2) = 5 × 2 / 3 = 3,33 V
```

| R1 | R2 | Tensão no GPIO34 | |
|---|---|---|---|
| 1 kΩ | 2 kΩ | 3,33 V | ideal |
| 1 kΩ | 1 kΩ + 1 kΩ em série | 3,33 V | se não tiver 2 kΩ |
| 1 kΩ | 2,2 kΩ | 3,44 V | ok (o limite do ESP32 é 3,6 V) |
| 10 kΩ | 20 kΩ | 3,33 V | ok a 9600 baud |

O esquemático completo, com as duas placas, está em [docs/img/esquematico.svg](../docs/img/esquematico.svg).

## O que o sketch faz

```mermaid
flowchart TD
    A([setup]) --> B["Serial a 9600<br/>linha '# Controlador...'"]
    B --> C["dht.begin<br/>espera 1,5 s para o sensor estabilizar"]
    C --> L{"passaram 2 s?"}
    L -- não --> L
    L -- sim --> R["lê temperatura e umidade<br/>NAN se falhar"]
    R --> M["monta a mensagem<br/>t1:Cel e u1:%RH"]
    M --> E["envia: $LAB,...*CS<br/>contador + 1"]
    E --> F{"falhou?"}
    F -- sim --> G["# falha na leitura do DHT11<br/>só para você ver"]
    F -- não --> L
    G --> L
```

- A temperatura vai com **1 casa decimal** (`t1:Cel:23.5`) e a umidade **sem casas** (`u1:%RH:61`).
- Se o sensor falhar, a mensagem **sai mesmo assim**, com o valor vazio (`t1:Cel:`). O monitor mostra "falha no sensor" e sabe que o Uno continua funcionando.
- Linhas que começam com `#` são mensagens para quem está olhando o Serial Monitor. O monitor ignora essas linhas.

## Testar o Uno sozinho

1. Grave o sketch e abra o **Serial Monitor a 9600 baud** (ou `make serial-controlador PORTA=/dev/ttyUSB0`).
2. Deve aparecer algo assim:
   ```
   # Controlador Bancada1 - Protocolo LAB v1
   $LAB,1,Bancada1,0,t1:Cel:24.0,u1:%RH:61*72
   $LAB,1,Bancada1,1,t1:Cel:24.0,u1:%RH:61*73
   ```
3. **O que aparece no Serial Monitor é exatamente o que o monitor recebe**, porque o mesmo pino TX vai para o USB e para o fio. Se as linhas `$LAB` aparecem aqui e não na tela, o problema está no fio, no divisor ou no GND.

Para conferir uma linha à mão, grave o exemplo **ProtocoloLab → Interpretador** em qualquer placa, cole a linha no Serial Monitor e veja o que ele entende.

## Ajustes

No início do `ControladorUno.ino`:

| Constante | Padrão | Significado |
|---|---|---|
| `NOME_CONTROLADOR` | `"Bancada1"` | Aparece no canto da tela. Até 12 caracteres, sem `$ , : *`. |
| `PINO_DHT` | `2` | Pino de dados do DHT11 |
| `TIPO_DHT` | `DHT11` | Troque para `DHT22` se mudar de sensor |
| `INTERVALO_MS` | `2000` | Intervalo entre mensagens (o DHT11 exige pelo menos 1 s) |

## Compilar e gravar

```bash
make controlador                              # compila
make gravar-controlador PORTA=/dev/ttyUSB0    # compila e grava
```

Na IDE do Arduino: placa **Arduino Uno**. A biblioteca ProtocoloLab precisa estar em `~/Arduino/libraries/`.

**Não é preciso desligar o fio do TX para gravar.** O ESP32 recebe o "ruído" da gravação, mas descarta,
porque essas linhas não começam com `$LAB` nem passam na soma de verificação.

## Usar outra placa

O protocolo foi feito para isso. Copie a leitura dos sensores para a placa nova, mantenha a montagem
da mensagem (`MensagemLab`) e escolha a serial:

| Placa | Tensão do TX | Serial a usar | Divisor? | Observação |
|---|---|---|---|---|
| Uno, Nano, Pro Mini 5 V | 5 V | `Serial` (D1) | **sim** | o Serial Monitor vê as mensagens |
| Mega 2560 | 5 V | `Serial1` (pino 18) ou `Serial` | **sim** | |
| ESP32 | 3,3 V | `Serial2` (qualquer pino, via `begin`) ou `Serial` | **não** | |
| ESP8266 | 3,3 V | `Serial1` (GPIO2, só TX) ou `Serial` | **não** | o `Serial1` deixa o USB livre para depuração |
| STM32 (Blue Pill, STM32duino) | 3,3 V | `Serial1` (PA9) | **não** | |
| ATtiny85 / ATtiny88 (ATTinyCore) | conforme a alimentação | `Serial` por software do ATTinyCore | só se for 5 V | consulte o pino TX na documentação do core |

> **Placa de 3,3 V: tire o divisor.** Com o divisor, 3,3 V cairiam para 2,2 V, abaixo do que o
> ESP32 garante reconhecer como nível alto. Ligue o TX direto no GPIO34.

Exemplo numa placa com `Serial1`:

```cpp
MensagemLab msg(Serial1);

void setup() { Serial1.begin(9600); }
```

## Decisões e motivos

| Decisão | Motivo |
|---|---|
| **Biblioteca DHT da Adafruit** | A mais usada no Uno, e o mesmo sensor já funcionava com ela num teste anterior |
| **Serial principal (D1) para o protocolo** | O mesmo fio vai para o monitor e, pelo USB, para o Serial Monitor do PC. Ver exatamente o que é enviado facilita muito a depuração. |
| **Linhas de depuração com `#`** | Podem passar pelo mesmo fio sem atrapalhar: o monitor só aceita linhas `$LAB` |
| **9600 baud** | Uma mensagem a cada 2 s ocupa menos de 10% da linha. É a velocidade com menor erro de clock no Uno (0,2%) e funciona até com serial por software. |
| **Mensagem a cada 2 s** | O DHT11 exige pelo menos 1 s entre leituras. Com 2 s há folga, e o tempo limite do monitor (10 s) tolera algumas mensagens perdidas. |
| **Enviar mesmo quando o sensor falha** | O contador continua subindo: o monitor distingue "sensor com falha" de "controlador desligado". |
| **Divisor de tensão com 2 resistores** | Um fio, num sentido só: é o suficiente e o mais barato. Um conversor de nível só seria necessário em comunicação nos dois sentidos. |
| **Não usar o AREF para baixar a tensão** | O AREF só muda a referência do `analogRead()`. A saída digital continua em 5 V. |

## Quando o DHT11 não responde (TIMEOUT)

Lista montada a partir de problemas reais deste projeto (a história está no [HISTORICO.md](../HISTORICO.md#fase-8--a-saga-do-dht11)):

1. **Pinagem vista de frente?** Com a grade virada para você: 1 VCC, 2 DATA, 3 NC, 4 GND.
2. **VCC e GND na ordem certa?** Confira com o multímetro, sem confiar na serigrafia. Se o sensor esquentou, pode ter queimado.
3. **Pull-up de 10 kΩ entre DATA e VCC?** No sensor de 4 pinos ele é obrigatório.
4. **Tensão nas pernas do sensor?** Meça VCC–GND **no próprio sensor**: deve dar cerca de 5 V e ficar firme quando você mexe nos fios.
5. **Desligue e religue a energia.** O DHT11 às vezes trava, e o botão RESET não resolve, porque o sensor continua alimentado.
6. **Teste o sensor em outra placa.** Se funcionar lá, o problema está no pino ou na placa. Se falhar lá também, o sensor está com defeito.
7. **Teste o pino** com o sketch `ferramentas/TestePino` (em placas ESP32) ou com um LED.

## Bibliotecas

| Biblioteca | Versão | Para quê |
|---|---|---|
| DHT sensor library (Adafruit) | 1.4.7 | Leitura do DHT11 |
| Adafruit Unified Sensor | 1.1.15 | Dependência da biblioteca acima |
| ProtocoloLab | 1.0.0 (nossa) | Montar as mensagens do Protocolo LAB v1 |
