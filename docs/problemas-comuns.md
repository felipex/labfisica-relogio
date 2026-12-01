# Problemas comuns

Cada item é um problema real que apareceu durante o desenvolvimento: o **sintoma**, a **causa** e a **solução**.
A história completa está no [HISTORICO.md](../HISTORICO.md).

## Sumário

- [Compilação](#compilação)
- [Gravação e porta serial](#gravação-e-porta-serial)
- [Tela e FabGL](#tela-e-fabgl)
- [Rede e hora](#rede-e-hora)
- [Pinos e hardware](#pinos-e-hardware)
- [Sensor DHT11](#sensor-dht11)
- [Comunicação controlador → monitor](#comunicação-controlador--monitor)

## Compilação

### `fatal error: freertos/FreeRTOS.h: No such file or directory`
- **Causa:** placa errada selecionada. Por exemplo, o log mostra `FQBN: arduino:avr:uno` compilando um sketch de ESP32.
- **Solução:** selecione **ESP32 Dev Module**. Com o arduino-cli, use `make monitor`, que já escolhe a placa.

### O FabGL não compila (erros em drivers de I2S ou de periféricos)
- **Causa:** core do ESP32 na versão 3.x.
- **Solução:** use o core **esp32 2.0.17** (`make preparar` instala essa versão).

### `redefinition of 'void setup()'` (ou de `loop`, ou de variáveis)
- **Causa:** há **dois `.ino` na mesma pasta**. A IDE junta todos num programa só.
- **Solução:** um sketch por pasta, com o nome da pasta igual ao do `.ino`.

### `Sketch too big` / `text section exceeds available space`
- **Causa:** o esquema de partição padrão reserva só 1,3 MB para o programa.
- **Solução:** escolha o esquema de partição **Huge APP**. O `Makefile` já usa esse esquema.

### `Multiple libraries were found for "DHT.h"`
- **Causa:** outra biblioteca instalada também tem um arquivo `DHT.h`.
- **Solução:** confira no log qual foi usada. Se não for a **DHT sensor library** da Adafruit, desinstale a outra.

### `fatal error: credenciais.h: No such file or directory` (TesteEduroam)
- **Causa:** o arquivo de credenciais não é versionado.
- **Solução:** `cp credenciais_exemplo.h credenciais.h` e preencha.

## Gravação e porta serial

### `Could not open /dev/ttyACM0, the port doesn't exist`, mas a porta existe
- **Causa:** **outro programa está segurando a porta**, quase sempre o **Serial Monitor da IDE**. Nessa versão do esptool, a mensagem "doesn't exist" aparece para qualquer falha ao abrir a porta.
- **Como confirmar:** `sudo lsof /dev/ttyACM0` (aparece `serial-mo...`).
- **Solução:** feche a aba do Serial Monitor antes de gravar, ou rode `pkill -f serial-monitor`.

### `Permission denied` na porta
- **Causa:** o usuário não está no grupo `dialout`.
- **Solução:** `sudo usermod -a -G dialout $USER`, e depois saia e entre de novo na sessão.

### A porta `ttyUSB0` aparece e some logo depois (Ubuntu)
- **Causa:** o pacote **brltty** (leitor de braile) "rouba" os adaptadores CH340/CH341.
- **Solução:** `sudo apt remove brltty`, e desconecte e reconecte a placa.

### Nenhuma porta aparece ao ligar a placa
- **Causa:** o cabo USB só carrega, sem fios de dados.
- **Como confirmar:** `sudo dmesg -w` não mostra nada ao conectar.
- **Solução:** troque o cabo.

### A gravação trava em `Connecting...`
- **Solução:** segure o botão **BOOT** da placa até a gravação começar.

## Tela e FabGL

### Acentos aparecem como dois símbolos estranhos
- **Causa:** o texto está em UTF-8, e as fontes do FabGL usam a tabela **CP437**.
- **Solução:** passe o texto pela função `cp437()` (em `tela.cpp`). A CP437 **não tem** `ã`, `õ` nem maiúsculas acentuadas (exceto `É` e `Ç`).

### Foto com degradês em faixas
- **Causa:** limitação do formato de 64 cores (2 bits por canal).
- **Solução:** desenhos, logos e pixel art ficam melhores que fotos.

### Travamentos ou reinícios com VGA e Wi-Fi ligados ao mesmo tempo
- **Causa:** falta de memória. O VGA 640x480 ocupa cerca de 150 KB, e o Wi-Fi com WPA2-Enterprise também consome bastante.
- **Solução:** a que o projeto usa. Conecte e acerte a hora **antes** de ligar o VGA, depois desligue o Wi-Fi. No portal, o VGA roda em 320x200.

## Rede e hora

### O eduroam não conecta
| Código no Serial | Significado | O que tentar |
|---|---|---|
| 15, 202 | Senha ou usuário incorretos | Confira os dados. Teste o usuário com e sem `@ufca.edu.br`. |
| 23 | Autenticação 802.1X recusada | Teste a identidade externa `anonymous@ufca.edu.br` |
| 204 | O servidor recusou as credenciais | Talvez seja exigido o certificado CA da instituição (peça à TI) |
| 201 | Rede não encontrada | Fora do alcance |

Use o `ferramentas/TesteEduroam` para ver cada etapa.

### `SEM REDE` em vermelho na tela, mas o Wi-Fi conecta
- **Causa:** a porta 123/UDP (NTP) pode estar bloqueada na rede.
- **Solução:** fale com a TI, ou use um módulo RTC (DS3231) no futuro.

### O endereço `labfisica-999.local` não abre
- **Causa:** alguns celulares Android não suportam mDNS.
- **Solução:** use `http://192.168.4.1`, que sempre funciona no portal.

### Durante o teste no portal, o celular desconecta
- **Causa:** normal. O ESP32 muda de canal para testar a rede.
- **Solução:** aguarde. A página volta sozinha, e o resultado também aparece no monitor.

## Pinos e hardware

### O ESP32 não inicializa, ou a gravação falha, depois de ligar algo no GPIO2 ou no GPIO12
- **Causa:** **pinos de boot.** O ESP32 lê esses pinos ao ligar. Nível alto no 12 faz o chip usar a tensão errada da flash, e nível alto no 2 impede a gravação.
- **Solução:** não ligue nesses pinos nada que os deixe em nível alto ao ligar, como um resistor de pull-up ou um sensor com pull-up. Botões ao GND com o pull-up **interno** são seguros.

### Um pino "livre" não funciona
- **Causa:** em placas como a TTGO VGA32, vários pinos estão ligados a outros circuitos. Um pino também pode estar danificado.
- **Solução:** confirme com o `ferramentas/TestePino` (saída com multímetro, entrada com jumper, onda quadrada para osciloscópio).

### O sensor esquentou ou não responde depois de ligado
- **Causa:** VCC e GND invertidos. **Já encontramos uma placa com a serigrafia invertida.**
- **Solução:** desligue na hora. Daí em diante, confira VCC e GND com o multímetro antes de ligar.

## Sensor DHT11

### `TIMEOUT` em toda leitura
Siga a ordem:
1. Rode o `ferramentas/TesteDHT` (no ESP32) e veja a etapa 1. **`0/20` sem pull-up** significa que o pino está solto: o resistor ou o sensor não chegam a ele.
2. Pinagem olhando **de frente**: 1 VCC, 2 DATA, 3 NC, 4 GND.
3. Resistor de 10 kΩ entre DATA e VCC (obrigatório no sensor de 4 pinos).
4. Tensão medida **nas pernas do sensor**.
5. **Desligue e religue a energia**: o DHT trava, e o RESET não resolve.
6. Teste o sensor em **outra placa**, para separar defeito do sensor de defeito do pino.

### A temperatura aparece sempre como `24.0`, `25.0`...
- **Causa:** normal. O DHT11 mede graus inteiros.

## Comunicação controlador → monitor

### O monitor mostra "aguardando o controlador..."
1. Abra o Serial Monitor **do controlador** a 9600 baud. As linhas `$LAB,...` aparecem?
   - Não aparecem: o problema está no controlador (sketch ou sensor).
   - Aparecem: continue.
2. O **GND** está ligado entre as placas?
3. O fio sai do **D1 (TX)** do Uno e chega ao **GPIO34**?
4. O **divisor** está certo? Meça cerca de 3,3 V no GPIO34 com o Uno ligado e parado.
5. As duas pontas estão a **9600 baud**?

### O Serial do monitor mostra `[receptor] linha descartada: ...`
- **Causa:** a linha chegou, mas falhou na conferência: soma errada, versão diferente, campo faltando etc.
- **Solução:** cole a linha no exemplo **ProtocoloLab → Interpretador**, ou confira o formato no [PROTOCOLO.md](../PROTOCOLO.md). Ruído no fio também corrompe linhas: mantenha o fio de GND junto do fio de sinal.

### A tela mostra "sem dados do controlador"
- **Causa:** chegaram mensagens, mas o contador parou de mudar há 10 s. O controlador foi desligado, travou ou o fio soltou.

### A tela mostra "falha no sensor"
- **Causa:** o controlador está funcionando, mas enviou a medida vazia (`t1:Cel:`), avisando que o sensor falhou. Veja a seção [Sensor DHT11](#sensor-dht11).
