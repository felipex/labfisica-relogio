#!/usr/bin/env python3
"""
Converte uma imagem PNG/JPG em um arquivo .h para usar com FabGL.

Formato de saida: RGBA2222 (1 byte por pixel, 64 cores + transparencia)
  bits 0-1 = vermelho, 2-3 = verde, 4-5 = azul, 6-7 = alfa

Uso:
  python3 converter_imagem.py foto.jpg imagem.h --largura 160
  python3 converter_imagem.py logo.png imagem.h --largura 120 --nome logo

Requer Pillow:  pip install pillow
"""
import argparse
from PIL import Image


def main():
    p = argparse.ArgumentParser(description="PNG/JPG -> .h RGBA2222 para FabGL")
    p.add_argument("entrada", help="arquivo de imagem (png, jpg, bmp...)")
    p.add_argument("saida", help="arquivo .h a gerar")
    p.add_argument("--largura", type=int, default=160,
                   help="largura final em pixels (altura proporcional). Padrao: 160")
    p.add_argument("--nome", default="imagem",
                   help="nome da variavel no .h. Padrao: imagem")
    args = p.parse_args()

    img = Image.open(args.entrada).convert("RGBA")

    # Redimensiona mantendo a proporcao
    largura = args.largura
    altura = max(1, round(img.height * largura / img.width))
    img = img.resize((largura, altura), Image.LANCZOS)

    dados = []
    raw = img.tobytes()  # R,G,B,A,R,G,B,A,...
    for i in range(0, len(raw), 4):
        r, g, b, a = raw[i], raw[i + 1], raw[i + 2], raw[i + 3]
        # Reduz cada canal de 0..255 para 0..3 (2 bits)
        r2, g2, b2 = (r + 42) // 85, (g + 42) // 85, (b + 42) // 85
        a2 = 3 if a >= 128 else 0          # opaco ou transparente
        dados.append(r2 | (g2 << 2) | (b2 << 4) | (a2 << 6))

    nome = args.nome
    with open(args.saida, "w") as f:
        f.write(f"// Gerado por converter_imagem.py a partir de {args.entrada}\n")
        f.write(f"// {largura}x{altura} pixels, formato RGBA2222, {len(dados)} bytes\n")
        f.write("#pragma once\n\n")
        f.write(f"const int {nome}_largura = {largura};\n")
        f.write(f"const int {nome}_altura  = {altura};\n\n")
        f.write(f"const uint8_t {nome}_dados[] = {{\n")
        for i in range(0, len(dados), 16):
            linha = ", ".join(f"0x{v:02X}" for v in dados[i:i + 16])
            f.write(f"  {linha},\n")
        f.write("};\n")

    print(f"OK: {args.saida} ({largura}x{altura}, {len(dados)} bytes)")


if __name__ == "__main__":
    main()
