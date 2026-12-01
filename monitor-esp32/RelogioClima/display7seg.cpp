#include "display7seg.h"

namespace seg7 {

const uint8_t DIGITOS[10] = {
  0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

void desenhar(fabgl::Canvas *canvas, int x, int y, int w, int h, int t,
              uint8_t segmentos, Color corLigado, Color corApagado)
{
  int meio = y + h / 2;
  // Retangulo de cada segmento: {x1, y1, x2, y2}
  int r[7][4] = {
    { x + t,     y,              x + w - t - 1, y + t - 1         },  // a
    { x + w - t, y + t,          x + w - 1,     meio - 1          },  // b
    { x + w - t, meio,           x + w - 1,     y + h - t - 1     },  // c
    { x + t,     y + h - t,      x + w - t - 1, y + h - 1         },  // d
    { x,         meio,           x + t - 1,     y + h - t - 1     },  // e
    { x,         y + t,          x + t - 1,     meio - 1          },  // f
    { x + t,     meio - t / 2,   x + w - t - 1, meio + t / 2 - 1  },  // g
  };
  for (int i = 0; i < 7; i++) {
    bool ligado = segmentos & (1 << i);
    canvas->setBrushColor(ligado ? corLigado : corApagado);
    canvas->fillRectangle(r[i][0], r[i][1], r[i][2], r[i][3]);
  }
}

}  // namespace seg7
