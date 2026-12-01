#include "tela.h"
#include "config.h"
#include "fabgl.h"
#include "display7seg.h"
#include <math.h>

namespace {

// ============================ CORES ============================
const Color COR_FUNDO   = Color::Black;
const Color COR_TITULO  = Color::Blue;
const Color COR_APAGADO = Color::Black;        // segmento desligado (teste Color::Blue)
const Color COR_RELOGIO = Color::BrightGreen;
const Color COR_TEMP    = Color::BrightYellow;
const Color COR_UMID    = Color::BrightCyan;
const Color COR_MOLDURA = Color::BrightBlack;  // cinza escuro
const Color COR_TEXTO   = Color::BrightWhite;

// =========================== POSICOES ===========================
// Relogio (HH:MM grande + segundos pequenos)
const int REL_Y = 70, REL_W = 80, REL_H = 150, REL_T = 14;
const int X_H1 = 60, X_H2 = 160, X_M1 = 290, X_M2 = 390;
const int SEG_W = 30, SEG_H = 55, SEG_T = 6;
const int SEG_Y = REL_Y + REL_H - SEG_H;
const int X_S1 = 500, X_S2 = 540;
// Paineis
const int PAINEL_Y1 = 295, PAINEL_Y2 = 470;
// Nome do no: canto superior direito, logo abaixo da barra de titulo
const int NO_Y = 46, NO_X_DIREITA = 627;
const int VAL_Y = 345, VAL_W = 40, VAL_H = 72, VAL_T = 8;

// ============================ ESTADO ============================
fabgl::VGA16Controller DisplayController;
fabgl::Canvas *canvas = nullptr;

// Ultimos valores recebidos (para redesenharTudo)
struct tm horaAtual = {};
bool temHora = false;
int minutoDesenhado = -1;
int diaDesenhado = -1;
String statusTexto;
bool statusOk = false;
float tempAtual = NAN, umidAtual = NAN;
String avisoAtual = "aguardando dados...";
String nomeNo;
int indiceNo = 0, totalNos = 0;
bool avisoBotaoVisivel = false;

// ======================= AUXILIARES =======================
void digito(int x, int y, int w, int h, int t, uint8_t segs, Color cor)
{
  seg7::desenhar(canvas, x, y, w, h, t, segs, cor, COR_APAGADO);
}

// Converte UTF-8 (como o editor salva) para CP437 (como as fontes do
// FabGL esperam). A CP437 nao tem ã, õ nem maiusculas acentuadas
// (exceto É e Ç): nesses casos usa a letra sem acento.
String cp437(const char *utf8)
{
  struct Par { uint16_t unicode; char cp; };
  static const Par TABELA[] = {
    {0xE1, '\xA0'}, {0xED, '\xA1'}, {0xF3, '\xA2'}, {0xFA, '\xA3'},  // á í ó ú
    {0xE9, '\x82'}, {0xE0, '\x85'}, {0xE2, '\x83'}, {0xEA, '\x88'},  // é à â ê
    {0xF4, '\x93'}, {0xE7, '\x87'}, {0xFC, '\x81'}, {0xF1, '\xA4'},  // ô ç ü ñ
    {0xC7, '\x80'}, {0xC9, '\x90'}, {0xB0, '\xF8'},                  // Ç É °
    {0xE3, 'a'}, {0xF5, 'o'}, {0xC3, 'A'}, {0xD5, 'O'},              // ã õ Ã Õ
    {0xC1, 'A'}, {0xC0, 'A'}, {0xC2, 'A'}, {0xCA, 'E'},              // Á À Â Ê
    {0xCD, 'I'}, {0xD3, 'O'}, {0xD4, 'O'}, {0xDA, 'U'},              // Í Ó Ô Ú
  };
  String saida;
  const uint8_t *p = (const uint8_t *)utf8;
  while (*p) {
    if (*p < 0x80) {
      saida += (char)*p++;
    } else if ((*p & 0xE0) == 0xC0 && p[1]) {
      uint16_t unicode = ((p[0] & 0x1F) << 6) | (p[1] & 0x3F);
      p += 2;
      char c = '?';
      for (const Par &par : TABELA) {
        if (par.unicode == unicode) { c = par.cp; break; }
      }
      saida += c;
    } else {
      p++;
    }
  }
  return saida;
}

void textoCentralizado(const fabgl::FontInfo *fonte, int y, int altura, const char *texto, Color cor)
{
  canvas->setBrushColor(COR_FUNDO);
  canvas->fillRectangle(0, y, canvas->getWidth() - 1, y + altura - 1);
  int largura = canvas->textExtent(fonte, texto);
  canvas->setPenColor(cor);
  canvas->drawText(fonte, (canvas->getWidth() - largura) / 2, y, texto);
}

// ======================= PARTES DA TELA =======================
void desenharLeiauteFixo()
{
  canvas->setBrushColor(COR_FUNDO);
  canvas->clear();
  canvas->setGlyphOptions(GlyphOptions().FillBackground(false));

  // Barra de titulo
  canvas->setBrushColor(COR_TITULO);
  canvas->fillRectangle(0, 0, 639, 39);
  canvas->setPenColor(COR_TEXTO);
  canvas->drawText(&fabgl::FONT_8x16, 16, 12, cp437("Laboratório de Física - UFCA").c_str());

  // Separador e molduras
  canvas->setPenColor(COR_MOLDURA);
  canvas->drawLine(20, 282, 619, 282);
  canvas->drawRectangle(20,  PAINEL_Y1, 310, PAINEL_Y2);
  canvas->drawRectangle(330, PAINEL_Y1, 619, PAINEL_Y2);

  // --- Painel de temperatura ---
  canvas->setPenColor(COR_TEMP);
  canvas->drawText(&fabgl::FONT_8x16, 35, 305, "TEMPERATURA");
  canvas->setPenColor(COR_TEXTO);                    // termometro
  canvas->drawRectangle(40, 340, 54, 420);
  canvas->setBrushColor(Color::BrightRed);
  canvas->fillRectangle(44, 375, 50, 425);
  canvas->fillEllipse(47, 430, 26, 26);
  canvas->setPenColor(COR_TEMP);                     // °C
  canvas->drawEllipse(240, VAL_Y + 8, 12, 12);
  digito(252, VAL_Y, VAL_W, VAL_H, VAL_T, seg7::LETRA_C, COR_TEMP);

  // --- Painel de umidade ---
  canvas->setPenColor(COR_UMID);
  canvas->drawText(&fabgl::FONT_8x16, 345, 305, "UMIDADE");
  fabgl::Point gota[] = { {360, 352}, {347, 395}, {373, 395} };
  canvas->setBrushColor(COR_UMID);
  canvas->fillPath(gota, 3);
  canvas->fillEllipse(360, 400, 28, 28);
  canvas->setPenColor(COR_UMID);
  canvas->drawText(&fabgl::FONT_std_24, 540, VAL_Y + 40, "%");
  canvas->setPenColor(COR_MOLDURA);
  canvas->drawRectangle(395, 430, 600, 444);
}

void desenharHoraMinuto(int hora, int minuto)
{
  digito(X_H1, REL_Y, REL_W, REL_H, REL_T, seg7::DIGITOS[hora / 10],   COR_RELOGIO);
  digito(X_H2, REL_Y, REL_W, REL_H, REL_T, seg7::DIGITOS[hora % 10],   COR_RELOGIO);
  digito(X_M1, REL_Y, REL_W, REL_H, REL_T, seg7::DIGITOS[minuto / 10], COR_RELOGIO);
  digito(X_M2, REL_Y, REL_W, REL_H, REL_T, seg7::DIGITOS[minuto % 10], COR_RELOGIO);
}

void desenharSegundos(int segundo)
{
  digito(X_S1, SEG_Y, SEG_W, SEG_H, SEG_T, seg7::DIGITOS[segundo / 10], COR_RELOGIO);
  digito(X_S2, SEG_Y, SEG_W, SEG_H, SEG_T, seg7::DIGITOS[segundo % 10], COR_RELOGIO);
}

void desenharDoisPontos(bool aceso)
{
  canvas->setBrushColor(aceso ? COR_RELOGIO : COR_APAGADO);
  canvas->fillRectangle(257, REL_Y + 40, 272, REL_Y + 55);
  canvas->fillRectangle(257, REL_Y + 95, 272, REL_Y + 110);
}

void desenharData(const struct tm &t)
{
  const char *DIAS[7] = { "Domingo", "Segunda-feira", "Terca-feira", "Quarta-feira",
                          "Quinta-feira", "Sexta-feira", "Sabado" };
  char texto[40];
  snprintf(texto, sizeof(texto), "%s, %02d/%02d/%04d",
           DIAS[t.tm_wday], t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
  textoCentralizado(&fabgl::FONT_std_24, 238, 30, texto, COR_TEXTO);
}

void desenharStatus()
{
  canvas->setBrushColor(COR_TITULO);                  // limpa o lado direito da barra
  canvas->fillRectangle(330, 8, 639, 31);
  if (statusTexto.length() == 0) return;
  int largura = canvas->textExtent(&fabgl::FONT_8x8, statusTexto.c_str());
  canvas->setPenColor(statusOk ? Color::BrightCyan : Color::BrightRed);
  canvas->drawText(&fabgl::FONT_8x8, 639 - 12 - largura, 16, statusTexto.c_str());
}

void desenharNo()
{
  canvas->setBrushColor(COR_FUNDO);
  canvas->fillRectangle(300, NO_Y - 2, 639, NO_Y + 17);
  if (nomeNo.length() == 0) return;

  String nome = cp437(nomeNo.c_str());
  String posicao = totalNos > 1 ? " (" + String(indiceNo) + "/" + String(totalNos) + ")" : String("");
  int larguraNome = canvas->textExtent(&fabgl::FONT_8x16, nome.c_str());
  int larguraPos  = posicao.length() ? canvas->textExtent(&fabgl::FONT_8x16, posicao.c_str()) : 0;
  int x = NO_X_DIREITA - larguraNome - larguraPos;

  canvas->setPenColor(COR_TEXTO);
  canvas->drawText(&fabgl::FONT_8x16, x, NO_Y, nome.c_str());
  if (larguraPos) {
    canvas->setPenColor(COR_MOLDURA);
    canvas->drawText(&fabgl::FONT_8x16, x + larguraNome, NO_Y, posicao.c_str());
  }
}

void desenharTemperatura(float temp)
{
  uint8_t d1, d2, d3;
  if (isnan(temp)) {
    d1 = d2 = d3 = seg7::TRACO;                               // "--.-"
  } else {
    int v = (int)roundf(temp * 10);                           // 23.5 -> 235
    if (v < 0)   v = 0;
    if (v > 999) v = 999;
    d1 = (v >= 100) ? seg7::DIGITOS[v / 100] : seg7::VAZIO;   // sem zero a esquerda
    d2 = seg7::DIGITOS[(v / 10) % 10];
    d3 = seg7::DIGITOS[v % 10];
  }
  digito(80,  VAL_Y, VAL_W, VAL_H, VAL_T, d1, COR_TEMP);
  digito(130, VAL_Y, VAL_W, VAL_H, VAL_T, d2, COR_TEMP);
  canvas->setBrushColor(COR_TEMP);                            // ponto decimal
  canvas->fillRectangle(176, VAL_Y + VAL_H - VAL_T, 176 + VAL_T - 1, VAL_Y + VAL_H - 1);
  digito(190, VAL_Y, VAL_W, VAL_H, VAL_T, d3, COR_TEMP);
}

void desenharUmidade(float umid)
{
  uint8_t d1, d2, d3;
  int v = 0;
  if (isnan(umid)) {
    d1 = seg7::VAZIO;
    d2 = d3 = seg7::TRACO;                                    // "--"
  } else {
    v = (int)roundf(umid);
    if (v < 0)   v = 0;
    if (v > 100) v = 100;
    d1 = (v == 100) ? seg7::DIGITOS[1] : seg7::VAZIO;
    d2 = (v >= 10)  ? seg7::DIGITOS[(v / 10) % 10] : seg7::VAZIO;
    d3 = seg7::DIGITOS[v % 10];
  }
  digito(395, VAL_Y, VAL_W, VAL_H, VAL_T, d1, COR_UMID);
  digito(440, VAL_Y, VAL_W, VAL_H, VAL_T, d2, COR_UMID);
  digito(485, VAL_Y, VAL_W, VAL_H, VAL_T, d3, COR_UMID);

  canvas->setBrushColor(COR_FUNDO);                           // barra
  canvas->fillRectangle(396, 431, 599, 443);
  if (v > 0) {
    canvas->setBrushColor(COR_UMID);
    canvas->fillRectangle(396, 431, 396 + (203 * v) / 100, 443);
  }
}

void desenharAviso()
{
  canvas->setBrushColor(COR_FUNDO);
  canvas->fillRectangle(21, 452, 309, 468);
  canvas->fillRectangle(331, 452, 618, 468);
  if (avisoAtual.length() == 0) return;
  canvas->setPenColor(COR_MOLDURA);
  canvas->drawText(&fabgl::FONT_8x8, 35,  456, avisoAtual.c_str());
  canvas->drawText(&fabgl::FONT_8x8, 345, 456, avisoAtual.c_str());
}

}  // namespace (interno)

// =================================================================
// Funcoes publicas
// =================================================================
namespace tela {

void iniciar()
{
  DisplayController.begin();
  DisplayController.setResolution(VGA_640x480_60Hz);
  canvas = new fabgl::Canvas(&DisplayController);
  redesenharTudo();
}

void redesenharTudo()
{
  desenharLeiauteFixo();
  minutoDesenhado = -1;
  diaDesenhado = -1;
  if (temHora) mostrarHora(horaAtual);
  desenharStatus();
  desenharNo();
  desenharTemperatura(tempAtual);
  desenharUmidade(umidAtual);
  desenharAviso();
  avisoBotaoVisivel = false;
}

void mostrarHora(const struct tm &t)
{
  horaAtual = t;
  temHora = true;
  if (t.tm_min != minutoDesenhado) {          // hora e minuto: so quando o minuto muda
    desenharHoraMinuto(t.tm_hour, t.tm_min);
    minutoDesenhado = t.tm_min;
  }
  desenharSegundos(t.tm_sec);
  desenharDoisPontos(t.tm_sec % 2 == 0);
  if (t.tm_mday != diaDesenhado) {            // data: so quando o dia muda
    desenharData(t);
    diaDesenhado = t.tm_mday;
  }
}

void mostrarStatus(const char *texto, bool ok)
{
  statusTexto = texto;
  statusOk = ok;
  desenharStatus();
}

void mostrarNo(const char *nome, int indice, int total)
{
  nomeNo = nome ? nome : "";
  indiceNo = indice;
  totalNos = total;
  desenharNo();
}

void mostrarClima(float temperatura, float umidade, const char *aviso)
{
  tempAtual = temperatura;
  umidAtual = umidade;
  avisoAtual = aviso ? aviso : "";
  desenharTemperatura(tempAtual);
  desenharUmidade(umidAtual);
  desenharAviso();
}

void mostrarAvisoBotao(bool visivel)
{
  if (visivel == avisoBotaoVisivel) return;
  if (visivel) {
    canvas->setBrushColor(Color::BrightRed);
    canvas->fillRectangle(170, 200, 470, 240);
    canvas->setPenColor(Color::BrightWhite);
    canvas->drawText(&fabgl::FONT_8x16, 194, 212, "Abrindo configuracao...");
    avisoBotaoVisivel = true;
  } else {
    redesenharTudo();                         // soltou antes dos 3 s
  }
}

// ---------------------- Modo configuracao ----------------------
void iniciarModoPortal()
{
  DisplayController.begin();
  DisplayController.setResolution(VGA_320x200_75Hz);
  canvas = new fabgl::Canvas(&DisplayController);
}

void desenharPortal(const InfoPortal &info)
{
  const fabgl::FontInfo *f = &fabgl::FONT_8x8;   // 40 colunas em 320x200
  canvas->setBrushColor(Color::Black);
  canvas->clear();
  canvas->setGlyphOptions(GlyphOptions().FillBackground(false));

  canvas->setBrushColor(Color::Blue);
  canvas->fillRectangle(0, 0, 319, 13);
  canvas->setPenColor(Color::BrightWhite);
  canvas->drawText(f, 88, 3, "MODO CONFIGURACAO");

  canvas->setPenColor(Color::White);
  canvas->drawText(f, 4, 22, "1. No celular, entre na rede Wi-Fi:");
  canvas->setPenColor(Color::BrightYellow);
  canvas->drawText(f, 28, 34, info.rede.c_str());
  canvas->setPenColor(Color::White);
  canvas->drawText(f, 28, 46, ("senha: " + info.senha).c_str());

  canvas->drawText(f, 4, 64, "2. Abra no navegador:");
  canvas->setPenColor(Color::BrightCyan);
  canvas->drawText(f, 28, 76, info.endereco.c_str());
  canvas->drawText(f, 28, 88, info.mdns.c_str());

  canvas->setPenColor(Color::BrightBlack);
  canvas->drawLine(4, 104, 315, 104);

  canvas->setPenColor(Color::White);
  canvas->drawText(f, 4, 112, "Situacao:");
  Color cor = info.cor == InfoPortal::Ok      ? Color::BrightGreen  :
              info.cor == InfoPortal::Erro    ? Color::BrightRed    :
              info.cor == InfoPortal::Atencao ? Color::BrightYellow : Color::White;
  canvas->setPenColor(cor);
  canvas->drawText(f, 4, 124, info.situacao.c_str());
  canvas->drawText(f, 4, 136, info.detalhe.c_str());

  canvas->setPenColor(Color::BrightBlack);
  String salvo = info.salvo.length() > 39 ? info.salvo.substring(0, 39) : info.salvo;
  canvas->drawText(f, 4, 160, salvo.c_str());
  canvas->drawText(f, 4, 180, "Fecha sozinho apos 5 min sem uso.");
  canvas->waitCompletion();
}

}  // namespace tela
