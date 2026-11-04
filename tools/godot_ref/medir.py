"""T4: mede os quadros do filme do Godot (RunRef) e escreve tests/fixtures/godot_ref/aoe.json.

Métrica (a mesma que tests/test_godot_ref.c implementa em C, de forma independente):
  luma L = 0.299 R + 0.587 G + 0.114 B (0..255, sRGB como gravado);
  S = pixels com L >= max(L) - 2; centroide = média de (x, y) de S, y de cima para baixo;
  pico = média de R, G, B na janela 7x7 centrada no centroide arredondado (recortada na borda), arredondada.
Uso: python tools/godot_ref/medir.py AoE01=<pasta> AoE02=<pasta> > tests/fixtures/godot_ref/aoe.json
     (cada pasta tem f00000000.png, f00000001.png, ... do --write-movie <pasta>/f.png)
"""
import json
import sys
from pathlib import Path

import numpy as np
from PIL import Image

QUADROS = [70, 90]


def medir(arquivo):
    rgb = np.asarray(Image.open(arquivo).convert("RGB"), dtype=np.float64)
    luma = 0.299 * rgb[..., 0] + 0.587 * rgb[..., 1] + 0.114 * rgb[..., 2]
    ys, xs = np.nonzero(luma >= luma.max() - 2)
    cx, cy = xs.mean(), ys.mean()
    x0, y0 = int(round(cx)), int(round(cy))
    h, w = luma.shape
    jan = rgb[max(0, y0 - 3):min(h, y0 + 4), max(0, x0 - 3):min(w, x0 + 4)]
    pico = [int(round(v)) for v in jan.reshape(-1, 3).mean(axis=0)]
    return {"pico": pico, "centroide": [round(float(cx), 2), round(float(cy), 2)], "resolucao": [w, h]}


def main(args):
    medidas = []
    for par in args:
        efeito, pasta = par.split("=", 1)
        for q in QUADROS:
            m = medir(Path(pasta) / f"f{q:08d}.png")
            medidas.append({"efeito": efeito, "quadro": q, **m})
    saida = {"godot": "4.7.2-stable", "fps": 60, "cena": "RunRef (VFX_AoE sem cenário)", "medidas": medidas}
    sys.stdout.write(json.dumps(saida, indent=2, ensure_ascii=False) + "\n")


if __name__ == "__main__":
    main(sys.argv[1:])
