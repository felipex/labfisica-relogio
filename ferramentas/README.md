# Ferramentas

Sketches pequenos que usamos durante o desenvolvimento. Servem para **diagnosticar problemas**
e como **exemplos** de FabGL. Todos são para ESP32 (`make ferramentas` compila todos).

| Sketch | Para que serve | Quando usar |
|---|---|---|
| [TestePino](TestePino/) | Testa um GPIO com multímetro, osciloscópio ou jumper: saída lenta, onda quadrada de 500 Hz, entrada com e sem pull-up. Comandos pelo Serial (115200). | Antes de usar um pino "livre" (confirme que ele funciona de verdade) |
| [TesteDHT](TesteDHT/) | Diagnóstico do DHT ligado direto no ESP32: nível do pino em repouso (fio, alimentação e pull-up), 5 leituras e detecção automática do modelo | Sensor dando TIMEOUT |
| [TesteEduroam](TesteEduroam/) | Conecta ao eduroam e mostra cada etapa: redes encontradas, autenticação (com o **motivo** da falha), IP, NTP, acesso à internet e memória livre | Antes de configurar o relógio numa rede nova |
| [HelloWorldFabGL](HelloWorldFabGL/) | Formas geométricas e textos em várias fontes, com comentários | Primeiro contato com o FabGL |
| [MostrarImagem](MostrarImagem/) | Mostra uma imagem PNG/JPG convertida pelo `converter_imagem.py` (formato RGBA2222, 64 cores) | Exibir logos e figuras |

## Observações

- **TesteEduroam**: copie `credenciais_exemplo.h` para `credenciais.h` e preencha. O `credenciais.h` está no `.gitignore`.
- **TesteDHT** usa a biblioteca **DHT sensor library for ESPx** (DHTesp), e não a da Adafruit.
- **MostrarImagem**: para converter a sua imagem, rode `python3 converter_imagem.py foto.jpg imagem.h --largura 160` (requer `pip install pillow`).
