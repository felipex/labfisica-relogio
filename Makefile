# =====================================================================
#  labfisica-relogio - compilacao com arduino-cli
#  Uso rapido:   make preparar   (uma vez)   e depois   make
#  Ajuda:        make ajuda
# =====================================================================

ARDUINO_CLI ?= arduino-cli
PORTA       ?= /dev/ttyACM0

# --- Placas (FQBN) ---------------------------------------------------
# Huge APP: o sketch do monitor (FabGL + Wi-Fi + portal) passa de 1,3 MB
FQBN_ESP32  := esp32:esp32:esp32:PartitionScheme=huge_app
FQBN_UNO    := arduino:avr:uno

# --- Versoes fixas (as que o projeto foi testado) ---------------------
URL_ESP32   := https://espressif.github.io/arduino-esp32/package_esp32_index.json
CORE_ESP32  := esp32:esp32@2.0.17
CORE_AVR    := arduino:avr@1.8.8
BIBLIOTECAS := "FabGL@1.0.9" \
               "DHT sensor library@1.4.7" \
               "Adafruit Unified Sensor@1.1.15" \
               "DHT sensor library for ESPx@1.19"

# --- Pastas ------------------------------------------------------------
LIBS        := libraries
BUILD       := build
MONITOR     := monitor-esp32/RelogioClima
CONTROLADOR := controlador-uno/ControladorUno
FERRAMENTAS := HelloWorldFabGL MostrarImagem TesteEduroam TesteDHT TestePino

COMPILAR    := $(ARDUINO_CLI) compile --libraries $(LIBS) --warnings default

.PHONY: tudo ajuda preparar monitor controlador ferramentas testar \
        gravar-monitor gravar-controlador serial-monitor serial-controlador limpar

tudo: monitor controlador

ajuda:
	@echo "Comandos:"
	@echo "  make preparar               instala cores e bibliotecas (versoes fixas)"
	@echo "  make                        compila monitor (ESP32) e controlador (Uno)"
	@echo "  make monitor | controlador  compila so um deles"
	@echo "  make ferramentas            compila os sketches de diagnostico"
	@echo "  make testar                 testa o protocolo no PC (precisa de g++)"
	@echo "  make gravar-monitor     PORTA=/dev/ttyACM0"
	@echo "  make gravar-controlador PORTA=/dev/ttyUSB0"
	@echo "  make serial-monitor     PORTA=...   (115200 baud)"
	@echo "  make serial-controlador PORTA=...   (9600 baud)"
	@echo "  make limpar                 apaga a pasta build/"

preparar:
	$(ARDUINO_CLI) core update-index --additional-urls $(URL_ESP32)
	$(ARDUINO_CLI) core install $(CORE_ESP32) --additional-urls $(URL_ESP32)
	$(ARDUINO_CLI) core install $(CORE_AVR)
	$(ARDUINO_CLI) lib update-index
	$(ARDUINO_CLI) lib install $(BIBLIOTECAS)

monitor:
	$(COMPILAR) --fqbn $(FQBN_ESP32) --build-path $(BUILD)/monitor $(MONITOR)

controlador:
	$(COMPILAR) --fqbn $(FQBN_UNO) --build-path $(BUILD)/controlador $(CONTROLADOR)

ferramentas:
	@test -f ferramentas/TesteEduroam/credenciais.h || \
	  cp ferramentas/TesteEduroam/credenciais_exemplo.h ferramentas/TesteEduroam/credenciais.h
	@for f in $(FERRAMENTAS); do \
	  echo "== $$f"; \
	  $(COMPILAR) --fqbn $(FQBN_ESP32) --build-path $(BUILD)/ferramentas/$$f ferramentas/$$f || exit 1; \
	done

testar:
	@mkdir -p $(BUILD)/testes
	g++ -std=c++11 -Wall -Wextra -Itestes/stubs -I$(LIBS)/ProtocoloLab/src \
	    testes/teste_protocolo.cpp $(LIBS)/ProtocoloLab/src/LabInterpretador.cpp \
	    -o $(BUILD)/testes/teste_protocolo
	$(BUILD)/testes/teste_protocolo

gravar-monitor: monitor
	$(ARDUINO_CLI) upload -p $(PORTA) --fqbn $(FQBN_ESP32) --input-dir $(BUILD)/monitor $(MONITOR)

gravar-controlador: controlador
	$(ARDUINO_CLI) upload -p $(PORTA) --fqbn $(FQBN_UNO) --input-dir $(BUILD)/controlador $(CONTROLADOR)

serial-monitor:
	$(ARDUINO_CLI) monitor -p $(PORTA) -c baudrate=115200

serial-controlador:
	$(ARDUINO_CLI) monitor -p $(PORTA) -c baudrate=9600

limpar:
	rm -rf $(BUILD)
