/*
  Hello World com FabGL - formas geométricas e fontes
  ----------------------------------------------------
  Placa: ESP32 Dev Module (core ESP32 2.0.17)
  Saída: VGA 640x480, 16 cores

  Estrutura de qualquer programa FabGL com vídeo:
    1. Criar o CONTROLADOR de vídeo (gera o sinal VGA)
    2. Iniciar o controlador e escolher a resolução
    3. Criar um CANVAS (a "folha" onde desenhamos)
    4. Escolher cores (pen = caneta/contorno/texto, brush = pincel/preenchimento)
    5. Chamar as funções de desenho
*/

#include "fabgl.h"

// 1. Controlador VGA de 16 cores (usa pouca memória, ideal para começar)
fabgl::VGA16Controller DisplayController;

void setup()
{
  // 2. Inicia o VGA. Sem parâmetros, usa os pinos padrão da placa TTGO VGA32:
  //    R=22/21, G=19/18, B=5/4, HSync=23, VSync=15
  //    Se sua ligação for diferente, veja DisplayController.begin(...) com pinos.
  DisplayController.begin();
  DisplayController.setResolution(VGA_640x480_60Hz);

  // 3. Cria o canvas ligado ao controlador
  fabgl::Canvas canvas(&DisplayController);

  // Limpa a tela com fundo azul
  canvas.setBrushColor(Color::Blue);
  canvas.clear();

  // ===================== FORMAS GEOMÉTRICAS =====================

  // --- Linha ---
  // drawLine(x1, y1, x2, y2) - a cor vem da "pen"
  canvas.setPenColor(Color::BrightWhite);
  canvas.drawLine(20, 60, 620, 60);

  // --- Retângulo só contorno ---
  // drawRectangle(x1, y1, x2, y2) - cantos opostos
  canvas.setPenColor(Color::BrightYellow);
  canvas.drawRectangle(30, 80, 150, 160);

  // --- Retângulo preenchido ---
  // fillRectangle usa a cor do "brush"
  canvas.setBrushColor(Color::BrightRed);
  canvas.fillRectangle(170, 80, 290, 160);

  // --- Círculo / elipse ---
  // drawEllipse(xCentro, yCentro, largura, altura)
  canvas.setPenColor(Color::BrightGreen);
  canvas.drawEllipse(370, 120, 80, 80);       // largura = altura -> círculo

  canvas.setBrushColor(Color::BrightMagenta);
  canvas.fillEllipse(500, 120, 140, 70);      // elipse preenchida

  // --- Triângulo (polígono) ---
  // Um polígono é uma lista de pontos
  fabgl::Point triangulo[] = { {90, 180}, {30, 260}, {150, 260} };
  canvas.setBrushColor(Color::BrightCyan);
  canvas.fillPath(triangulo, 3);              // preenchido
  canvas.setPenColor(Color::BrightWhite);
  canvas.drawPath(triangulo, 3);              // contorno por cima

  // --- Estrela de 5 pontas (polígono com 10 pontos) ---
  fabgl::Point estrela[] = {
    {230, 175}, {242, 205}, {275, 207}, {250, 228}, {258, 260},
    {230, 242}, {202, 260}, {210, 228}, {185, 207}, {218, 205}
  };
  canvas.setBrushColor(Color::BrightYellow);
  canvas.fillPath(estrela, 10);

  // --- Pixels soltos ---
  // setPixel(x, y) - desenha um ponto com a cor da pen
  canvas.setPenColor(Color::White);
  for (int i = 0; i < 200; i++) {
    canvas.setPixel(320 + random(300), 180 + random(80));
  }

  // ========================== TEXTOS ==========================
  // drawText(&fonte, x, y, "texto")
  // A cor do texto vem da pen. Por padrão o fundo da letra é pintado
  // com o brush; FillBackground(false) deixa o fundo transparente.
  canvas.setGlyphOptions(GlyphOptions().FillBackground(false));

  // Título com fonte proporcional grande
  canvas.setPenColor(Color::BrightWhite);
  canvas.drawText(&fabgl::FONT_std_24, 20, 20, "Hello World - FabGL!");

  // Fontes de largura fixa (o nome indica largura x altura do caractere)
  canvas.setPenColor(Color::BrightYellow);
  canvas.drawText(&fabgl::FONT_8x8,  20, 290, "FONT_8x8: pequena e compacta");

  canvas.setPenColor(Color::BrightGreen);
  canvas.drawText(&fabgl::FONT_8x16, 20, 310, "FONT_8x16: estilo terminal");

  canvas.setPenColor(Color::BrightCyan);
  canvas.drawText(&fabgl::FONT_10x20, 20, 335, "FONT_10x20: maior");

  // Fontes com estilo
  canvas.setPenColor(Color::BrightMagenta);
  canvas.drawText(&fabgl::FONT_COURIER_8x14, 20, 365, "FONT_COURIER_8x14: maquina de escrever");

  canvas.setPenColor(Color::BrightRed);
  canvas.drawText(&fabgl::FONT_OLDENGL_8x16, 20, 385, "FONT_OLDENGL_8x16: gotica");

  canvas.setPenColor(Color::White);
  canvas.drawText(&fabgl::FONT_LCD_8x14, 20, 410, "FONT_LCD_8x14: 0123456789");

  // Efeitos com GlyphOptions: negrito, itálico, sublinhado, largura dupla
  canvas.setPenColor(Color::BrightYellow);
  canvas.setGlyphOptions(GlyphOptions().FillBackground(false).Bold(true));
  canvas.drawText(&fabgl::FONT_8x16, 360, 290, "Negrito");

  canvas.setGlyphOptions(GlyphOptions().FillBackground(false).Italic(true));
  canvas.drawText(&fabgl::FONT_8x16, 360, 310, "Italico");

  canvas.setGlyphOptions(GlyphOptions().FillBackground(false).Underline(true));
  canvas.drawText(&fabgl::FONT_8x16, 360, 330, "Sublinhado");

  canvas.setGlyphOptions(GlyphOptions().FillBackground(false).DoubleWidth(1));
  canvas.drawText(&fabgl::FONT_8x16, 360, 350, "Largo");

  // Texto com fundo pintado (FillBackground = true)
  canvas.setGlyphOptions(GlyphOptions().FillBackground(true));
  canvas.setBrushColor(Color::BrightWhite);
  canvas.setPenColor(Color::Black);
  canvas.drawText(&fabgl::FONT_8x16, 360, 380, " Texto com fundo ");

  // Rodapé
  canvas.setGlyphOptions(GlyphOptions().FillBackground(false));
  canvas.setPenColor(Color::BrightBlack);
  canvas.drawText(&fabgl::FONT_std_14, 20, 450, "Resolucao 640x480 - origem (0,0) no canto superior esquerdo");

  // Garante que todos os comandos de desenho foram executados
  canvas.waitCompletion();
}

void loop()
{
  // Nada aqui: a imagem fica parada na tela.
  // O FabGL continua gerando o sinal VGA sozinho, em segundo plano.
  vTaskDelay(1000 / portTICK_PERIOD_MS);
}
