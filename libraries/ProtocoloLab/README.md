# ProtocoloLab

Implementação de referência do [Protocolo LAB v1](../../PROTOCOLO.md): mensagens de sensores em
**uma linha de texto**, no estilo NMEA 0183, com unidades do **SenML (RFC 8428)** e soma de verificação.

```
$LAB,1,Bancada1,42,t1:Cel:23.5,u1:%RH:61*46
```

O **mesmo código** é usado pelo controlador (que envia) e pelo monitor (que recebe), então os dois
lados nunca divergem.

| Parte | Arquivo | Depende de | Funciona em |
|---|---|---|---|
| Emissor (`MensagemLab`) | `LabEmissor.h` | classe `Print` do Arduino | AVR, ESP32, ESP8266, STM32... |
| Interpretador (`labInterpretar`) | `LabInterpretador.h/.cpp` | nada (C++ puro) | qualquer placa **e o PC** (testes) |
| Constantes | `LabProtocolo.h` | – | – |

## Enviar (controlador)

```cpp
#include <ProtocoloLab.h>

MensagemLab msg(Serial);          // ou Serial1, Serial2, SoftwareSerial...

void loop() {
  msg.iniciar("Bancada1");        // $LAB,1,Bancada1,<contador>
  msg.medida("t1", "Cel", 23.5);  // ,t1:Cel:23.5   (1 casa decimal)
  msg.medida("u1", "%RH", 61, 0); // ,u1:%RH:61     (0 casas)
  msg.enviar();                   // *CS\r\n e incrementa o contador
  delay(2000);
}
```

- Um valor `NAN` sai **vazio** (`t1:Cel:`), que no protocolo significa "o sensor falhou".
- A soma de verificação é calculada enquanto os caracteres são enviados, sem guardar a linha na memória. Isso importa em placas com pouca RAM.

## Receber (monitor)

```cpp
MensagemLabLida m;
if (labInterpretar(linha, m)) {            // confere moldura, soma, versão e campos
  const MedidaLab *t = labProcurar(m, "Cel");
  if (t && !t->falha) mostrar(t->valor);
}
```

`MensagemLabLida` traz `nome`, `contador`, `quantidade` e até 8 `medidas`, cada uma com `id`,
`unidade`, `valor` e `falha`.

## Exemplos

- **Emissor**: envia valores simulados a cada 2 s, em qualquer placa.
- **Interpretador**: um "farejador". Cole uma linha no Serial Monitor e veja o que foi entendido. Útil para validar um controlador novo.

## Testes

Na raiz do repositório, `make testar` compila o emissor e o interpretador no PC e confere que eles
concordam e que linhas defeituosas são rejeitadas.
