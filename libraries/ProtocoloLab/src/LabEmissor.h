/*
  LabEmissor.h - monta e envia mensagens do Protocolo LAB v1
  ==========================================================
  Lado do CONTROLADOR. Funciona em qualquer placa com o framework
  Arduino (AVR, ESP32, ESP8266, STM32...): so depende da classe Print.

    MensagemLab msg(Serial);              // ou Serial1, SoftwareSerial...
    msg.iniciar("Bancada1");
    msg.medida("t1", "Cel", 23.5);        // 1 casa decimal (padrao)
    msg.medida("u1", "%RH", 61, 0);       // 0 casas decimais
    msg.enviar();

  Resultado:  $LAB,1,Bancada1,0,t1:Cel:23.5,u1:%RH:61*70
  Valor NAN (ex.: falha do sensor) sai vazio, como manda o protocolo.
*/
#pragma once

#include <Arduino.h>
#include <math.h>
#include "LabProtocolo.h"

class MensagemLab : public Print {
public:
  explicit MensagemLab(Print &saida) : _saida(saida) {}

  // Comeca uma mensagem: "$LAB,1,<nome>,<contador>"
  void iniciar(const char *nome)
  {
    _saida.write('$');                  // o '$' nao entra na soma
    _cs = 0;
    _somando = true;
    print(F("LAB,"));
    print((unsigned long)LAB_VERSAO);
    print(',');
    print(nome);
    print(',');
    print((unsigned long)_contador);    // conversao explicita: igual em AVR, ESP e STM32
  }

  // Acrescenta ",<id>:<unidade>:<valor>"; NAN vira valor vazio (falha)
  void medida(const char *id, const char *unidade, float valor, uint8_t casas = 1)
  {
    print(',');
    print(id);
    print(':');
    print(unidade);
    print(':');
    if (!isnan(valor) && !isinf(valor)) print(valor, casas);
  }

  // Fecha a mensagem: "*<CS>\r\n" e prepara o proximo contador
  void enviar()
  {
    _somando = false;
    const char HEX_DIG[] = "0123456789ABCDEF";
    _saida.write('*');
    _saida.write(HEX_DIG[_cs >> 4]);
    _saida.write(HEX_DIG[_cs & 0x0F]);
    _saida.write('\r');
    _saida.write('\n');
    _contador++;
  }

  // Tudo o que passa por aqui entra na soma de verificacao (XOR)
  size_t write(uint8_t c) override
  {
    if (_somando) _cs ^= c;
    return _saida.write(c);
  }
  using Print::write;

private:
  Print &_saida;
  uint8_t _cs = 0;
  bool _somando = false;
  uint16_t _contador = 0;
};
