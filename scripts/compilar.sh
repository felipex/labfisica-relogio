#!/usr/bin/env bash
# =====================================================================
#  labfisica-relogio - compilacao com arduino-cli (alternativa ao make)
#
#  Uso:  ./scripts/compilar.sh <comando> [PORTA]
#        ./scripts/compilar.sh preparar
#        ./scripts/compilar.sh tudo
#        ./scripts/compilar.sh gravar-monitor /dev/ttyACM0
#
#  Os comandos sao os mesmos do Makefile:  ./scripts/compilar.sh ajuda
# =====================================================================
set -euo pipefail

# Roda sempre a partir da raiz do repositorio
cd "$(dirname "$0")/.."

ARDUINO_CLI="${ARDUINO_CLI:-arduino-cli}"
PORTA="${2:-${PORTA:-/dev/ttyACM0}}"

FQBN_ESP32="esp32:esp32:esp32:PartitionScheme=huge_app"
FQBN_UNO="arduino:avr:uno"

URL_ESP32="https://espressif.github.io/arduino-esp32/package_esp32_index.json"
CORE_ESP32="esp32:esp32@2.0.17"
CORE_AVR="arduino:avr@1.8.8"
BIBLIOTECAS=("FabGL@1.0.9"
             "DHT sensor library@1.4.7"
             "Adafruit Unified Sensor@1.1.15"
             "DHT sensor library for ESPx@1.19")

LIBS="libraries"
BUILD="build"
MONITOR="monitor-esp32/RelogioClima"
CONTROLADOR="controlador-uno/ControladorUno"
FERRAMENTAS=(HelloWorldFabGL MostrarImagem TesteEduroam TesteDHT TestePino)

compilar() {   # compilar <fqbn> <pasta-build> <sketch>
  "$ARDUINO_CLI" compile --libraries "$LIBS" --warnings default \
    --fqbn "$1" --build-path "$BUILD/$2" "$3"
}

ajuda() {
  cat <<'EOF'
Comandos:
  preparar               instala cores e bibliotecas (versoes fixas)
  tudo                   compila monitor (ESP32) e controlador (Uno)
  monitor | controlador  compila so um deles
  ferramentas            compila os sketches de diagnostico
  testar                 testa o protocolo no PC (precisa de g++)
  gravar-monitor     [PORTA]
  gravar-controlador [PORTA]
  serial-monitor     [PORTA]   (115200 baud)
  serial-controlador [PORTA]   (9600 baud)
  limpar                 apaga a pasta build/
EOF
}

case "${1:-tudo}" in
  ajuda|-h|--help) ajuda ;;

  preparar)
    "$ARDUINO_CLI" core update-index --additional-urls "$URL_ESP32"
    "$ARDUINO_CLI" core install "$CORE_ESP32" --additional-urls "$URL_ESP32"
    "$ARDUINO_CLI" core install "$CORE_AVR"
    "$ARDUINO_CLI" lib update-index
    "$ARDUINO_CLI" lib install "${BIBLIOTECAS[@]}"
    ;;

  monitor)     compilar "$FQBN_ESP32" monitor "$MONITOR" ;;
  controlador) compilar "$FQBN_UNO" controlador "$CONTROLADOR" ;;
  tudo)
    compilar "$FQBN_ESP32" monitor "$MONITOR"
    compilar "$FQBN_UNO" controlador "$CONTROLADOR"
    ;;

  ferramentas)
    [ -f ferramentas/TesteEduroam/credenciais.h ] || \
      cp ferramentas/TesteEduroam/credenciais_exemplo.h ferramentas/TesteEduroam/credenciais.h
    for f in "${FERRAMENTAS[@]}"; do
      echo "== $f"
      compilar "$FQBN_ESP32" "ferramentas/$f" "ferramentas/$f"
    done
    ;;

  testar)
    mkdir -p "$BUILD/testes"
    g++ -std=c++11 -Wall -Wextra -Itestes/stubs -I"$LIBS/ProtocoloLab/src" \
        testes/teste_protocolo.cpp "$LIBS/ProtocoloLab/src/LabInterpretador.cpp" \
        -o "$BUILD/testes/teste_protocolo"
    "$BUILD/testes/teste_protocolo"
    ;;

  gravar-monitor)
    compilar "$FQBN_ESP32" monitor "$MONITOR"
    "$ARDUINO_CLI" upload -p "$PORTA" --fqbn "$FQBN_ESP32" --input-dir "$BUILD/monitor" "$MONITOR"
    ;;
  gravar-controlador)
    compilar "$FQBN_UNO" controlador "$CONTROLADOR"
    "$ARDUINO_CLI" upload -p "$PORTA" --fqbn "$FQBN_UNO" --input-dir "$BUILD/controlador" "$CONTROLADOR"
    ;;

  serial-monitor)     "$ARDUINO_CLI" monitor -p "$PORTA" -c baudrate=115200 ;;
  serial-controlador) "$ARDUINO_CLI" monitor -p "$PORTA" -c baudrate=9600 ;;

  limpar) rm -rf "$BUILD" ;;

  *) echo "Comando desconhecido: $1"; echo; ajuda; exit 1 ;;
esac
