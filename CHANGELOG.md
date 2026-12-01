# Changelog

Mudanças do projeto, da mais recente para a mais antiga. O formato segue o
[Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/). A história detalhada,
com os motivos de cada mudança, está no [HISTORICO.md](HISTORICO.md).

## [1.0.0] - 2026-11-30

Primeira versão publicada.

### Adicionado
- Biblioteca **ProtocoloLab**: emissor (qualquer placa Arduino) e interpretador (C++ puro), o mesmo código nos dois lados.
- Controlador **ControladorUno**: DHT11 no Uno, enviando no Protocolo LAB v1 a 9600 baud.
- Módulo `receptor` no monitor: UART2 no GPIO34, numa tarefa no núcleo 0.
- Especificação **PROTOCOLO.md** (envelope NMEA + unidades SenML, soma de verificação XOR).
- 26 testes do protocolo no PC (`make testar`).
- `Makefile` e `scripts/compilar.sh` com as versões fixadas, e compilação automática no GitHub.
- Documentação: READMEs, esquemático, histórico, problemas comuns e ferramentas de diagnóstico.

### Mudado
- O botão CONFIG voltou para o **GPIO14**.
- A tela mostra o nome do controlador no canto superior direito.

### Removido
- Barramento I2C e rotação entre vários nós (veja a versão 0.4).

## [0.4] - 2026-11-27 (descontinuada)

### Adicionado
- Nós no barramento I2C (o monitor como mestre), com pacote binário de 29 bytes e CRC-8.
- Tela alternando entre os nós, com o nome de cada um.

### Removido
- DHT11 ligado direto no ESP32 (defeito no pino da placa e falta de pinos livres).

## [0.3] - 2026-11-26 (descontinuada)

### Adicionado
- Código em módulos (`rede`, `hora`, `tela`, `display7seg`, `sensor`) com `namespace`.
- DHT11 no ESP32, lido numa tarefa no outro núcleo.
- Botão de configuração dedicado.

## [0.2] - 2026-11-25

### Adicionado
- Hora pela rede **eduroam** (WPA2-Enterprise) via NTP, com o Wi-Fi desligado antes do VGA.
- Reinício diário para ressincronizar.
- Portal de configuração e biblioteca **PortalWiFi** (eduroam ou rede doméstica).

## [0.1] - 2026-11-25

### Adicionado
- Relógio VGA 640x480 com dígitos de 7 segmentos, data e painéis de temperatura e umidade.
- Conversão de acentos para CP437.
- Hora inicial a partir da data da compilação.
