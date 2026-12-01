/*
  Mostrar uma imagem PNG/JPG com FabGL
  ------------------------------------
  1. Converta a imagem no computador:
       python3 converter_imagem.py foto.jpg imagem.h --largura 160
  2. Coloque o imagem.h na mesma pasta deste sketch
  3. Compile e envie

  Por que outro controlador?
  O VGA16Controller do exemplo anterior so tem 16 cores, e uma foto
  ficaria muito feia. Aqui usamos o VGAController, de 64 cores, que casa
  direto com o formato RGBA2222 gerado pelo conversor. Ele gasta 1 byte
  por pixel, entao usamos 320x200 (64 KB de RAM). Em 640x480 seriam
  300 KB, mais do que o ESP32 tem livre.
*/

#include "fabgl.h"
#include "imagem.h"   // gerado pelo converter_imagem.py

fabgl::VGAController DisplayController;

void setup()
{
  DisplayController.begin();
  DisplayController.setResolution(VGA_320x200_75Hz);

  fabgl::Canvas canvas(&DisplayController);

  // Fundo
  canvas.setBrushColor(RGB888(0, 0, 64));
  canvas.clear();

  // Cria o objeto Bitmap apontando para os dados do imagem.h
  // Bitmap(largura, altura, dados, formato)
  fabgl::Bitmap bitmap(imagem_largura, imagem_altura,
                       imagem_dados, fabgl::PixelFormat::RGBA2222);

  // Desenha centralizado na tela
  int x = (canvas.getWidth()  - imagem_largura) / 2;
  int y = (canvas.getHeight() - imagem_altura)  / 2;
  canvas.drawBitmap(x, y, &bitmap);

  // Legenda
  canvas.setGlyphOptions(GlyphOptions().FillBackground(false));
  canvas.setPenColor(RGB888(255, 255, 255));
  canvas.drawText(&fabgl::FONT_8x8, 4, 4, "Imagem com FabGL");

  // O canvas desenha em segundo plano; espera terminar antes de
  // sair do setup(), porque o 'bitmap' deixa de existir aqui.
  canvas.waitCompletion();
}

void loop()
{
  vTaskDelay(1000 / portTICK_PERIOD_MS);
}
