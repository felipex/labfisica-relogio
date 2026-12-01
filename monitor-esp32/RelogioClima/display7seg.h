/*
  display7seg.h - digitos de "display de 7 segmentos" desenhados com
  retangulos num Canvas do FabGL. Reaproveitavel em outros projetos.

       a
     f   b       Cada bit de um byte liga um segmento:
       g         a=bit0, b=bit1, c=bit2, d=bit3, e=bit4, f=bit5, g=bit6
     e   c
       d
*/
#pragma once

#include "fabgl.h"

namespace seg7 {

  extern const uint8_t DIGITOS[10];    // 0 a 9
  const uint8_t TRACO   = 0x40;        // "-"
  const uint8_t VAZIO   = 0x00;        // apagado
  const uint8_t LETRA_C = 0x39;        // "C"

  // (x, y) = canto superior esquerdo; w/h = largura/altura; t = espessura
  // corLigado/corApagado = cor dos segmentos acesos/apagados
  void desenhar(fabgl::Canvas *canvas, int x, int y, int w, int h, int t,
                uint8_t segmentos, Color corLigado, Color corApagado);

}
