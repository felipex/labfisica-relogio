/*
  tela.h - tudo o que aparece no monitor VGA

  A tela nao sabe de onde vem os dados (rede, relogio, sensor): ela so
  recebe valores e desenha. Ela guarda os ultimos valores recebidos para
  conseguir redesenhar tudo sozinha quando preciso.
*/
#pragma once

#include <Arduino.h>
#include <time.h>

// Informacoes mostradas na tela do modo configuracao
struct InfoPortal {
  enum Cor { Normal, Atencao, Ok, Erro };
  String rede;        // nome da rede do portal
  String senha;       // senha da rede do portal
  String endereco;    // ex.: http://192.168.4.1
  String mdns;        // ex.: http://labfisica-999.local
  String situacao;
  String detalhe;
  String salvo;       // rede/usuario ja salvos
  Cor cor = Normal;
};

namespace tela {

  // ---- Modo normal (VGA 640x480, 16 cores) ----
  void iniciar();
  void mostrarHora(const struct tm &t);                 // so redesenha o que mudou
  void mostrarStatus(const char *texto, bool ok);       // canto direito da barra de titulo
  void mostrarNo(const char *nome, int indice, int total);  // canto superior direito; indice comeca em 1
  void mostrarClima(float temperatura, float umidade, const char *aviso);  // aviso = nullptr se ok
  void mostrarAvisoBotao(bool visivel);                 // faixa "segure 3 s..."
  void redesenharTudo();

  // ---- Modo configuracao (VGA 320x200, sobra memoria para o Wi-Fi) ----
  void iniciarModoPortal();
  void desenharPortal(const InfoPortal &info);

}
