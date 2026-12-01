# Protocolo LAB, versão 1

Contrato entre o **controlador** (qualquer placa que leia sensores) e o **monitor**
(ESP32 TTGO VGA32). A comunicação é **num sentido só**: controlador → monitor.

O formato combina dois padrões conhecidos: o **envelope do NMEA 0183** (o formato de texto dos GPS,
com `$` no início e soma de verificação no fim) e as **unidades do SenML (RFC 8428)**.
A implementação de referência é a biblioteca [ProtocoloLab](libraries/ProtocoloLab/), usada pelos
dois lados e testada com `make testar`.

## Ligação física

| Item | Valor |
|---|---|
| Meio | UART (serial), só o TX do controlador → RX do monitor (GPIO34) |
| Formato | 9600 baud, 8 bits, sem paridade, 1 stop bit (8N1) |
| GND | Comum entre as duas placas (obrigatório) |
| Controlador de 5 V | Divisor de tensão no fio: TX → 1 kΩ → GPIO34, e GPIO34 → 2 kΩ → GND |
| Controlador de 3,3 V | Ligação direta, sem o divisor |

## Formato da mensagem

Uma mensagem por linha, em texto ASCII:

```
$LAB,<versão>,<nome>,<contador>,<medida>[,<medida>...]*<CS>\r\n
```

| Campo | Conteúdo |
|---|---|
| `$` | Início da mensagem |
| `LAB` | Tipo da mensagem |
| `<versão>` | Versão do protocolo: `1` |
| `<nome>` | Nome do controlador, com 1 a 12 caracteres, sem `$ , : *`. Aparece na tela. |
| `<contador>` | Número inteiro que **muda a cada mensagem nova** (pode voltar a 0) |
| `<medida>` | `<id>:<unidade>:<valor>` (veja abaixo). De 1 a 8 medidas. |
| `*<CS>` | Soma de verificação: 2 dígitos hexadecimais (veja abaixo) |
| `\r\n` | Fim da linha (o monitor também aceita só `\n`) |

Tamanho máximo: **120 caracteres** por linha.

### Medida: `<id>:<unidade>:<valor>`

- **`<id>`**: identifica o sensor no controlador, com 1 a 8 caracteres. Exemplos: `t1`, `u1`, `t2`.
- **`<unidade>`**: nome de unidade do **SenML (RFC 8428)**. É a unidade que diz ao monitor o que foi medido.
- **`<valor>`**: número decimal com **ponto**, por exemplo `23.5` ou `-4`.
  **Valor vazio indica que o sensor falhou** nesta leitura: `t1:Cel:`.

| Unidade | Grandeza | Onde aparece no monitor (v1) |
|---|---|---|
| `Cel` | temperatura em °C | painel TEMPERATURA (1ª medida `Cel` da linha) |
| `%RH` | umidade relativa em % | painel UMIDADE (1ª medida `%RH` da linha) |
| `lx` | luminosidade | (reservado: ignorado na v1) |
| `hPa` | pressão | (reservado: ignorado na v1) |
| `V` | tensão | (reservado: ignorado na v1) |

Unidades desconhecidas são **ignoradas** pelo monitor, sem invalidar a linha.

### Soma de verificação (CS)

É o **XOR de todos os caracteres entre o `$` e o `*`** (sem incluir nenhum dos dois), escrito
com 2 dígitos hexadecimais. É o mesmo método do NMEA 0183 (GPS).

## Exemplos

```
$LAB,1,Bancada1,42,t1:Cel:23.5,u1:%RH:61*46     leitura normal
$LAB,1,Bancada1,43,t1:Cel:,u1:%RH:*5A           o sensor falhou
```

## Regras

1. O controlador envia uma mensagem **a cada 2 s** (recomendado). Ele envia mesmo quando o sensor falha, com o valor vazio, para mostrar que está vivo.
2. O monitor **ignora toda linha que não começa com `$LAB,`**. Por isso, o controlador pode enviar mensagens de depuração pelo mesmo fio (recomendado: começar com `#`).
3. O monitor **descarta** linhas com soma de verificação errada, versão diferente de `1`, campos faltando ou mais de 120 caracteres.
4. Se o contador não mudar por **10 s**, o monitor mostra "sem dados".
5. Para evoluir: campos novos entram no **fim** da mensagem e incrementam a versão.

## Padrões avaliados

| Padrão | Por que não foi usado diretamente |
|---|---|
| **SenML** (RFC 8428, JSON) | O padrão não tem soma de verificação, e o JSON é longo e pesado para placas pequenas. **Adotamos as unidades dele.** |
| **NMEA 0183** | É específico de navegação. **Adotamos o envelope** (`$...*CS`) e o método da soma. |
| **Cayenne LPP** (binário) | Ótimo para I2C e LoRa. Numa serial, o texto legível vale mais que a economia de bytes. |
| **Modbus** | Robusto e industrial, mas é muito mais do que o necessário para um fio de 1 metro num sentido só. |
