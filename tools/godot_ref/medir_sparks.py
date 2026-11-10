"""Diagnostico S3 das capturas isoladas de VFX_Sparks no Godot 4.7.2.

Uso: python tools/godot_ref/medir_sparks.py RAIZ_CAPTURAS
Pastas: RAIZ/VFX_Sparks01_100007/f00000025.png etc. (tambem Sparks02).
Mascara: 299R + 587G + 114B >= 84912 (luma do fundo + 60).
Area e desvio padrao populacional x/y sao medidos por seed; a media e o erro
padrao relativo usam 48 seeds espacadas. Mascaras vazias contam como area zero
e nao entram no calculo de dispersao. Este relatorio nao gera oraculo.
"""
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image

CAMADAS = ("VFX_Sparks01", "VFX_Sparks02")
QUADROS = (25, 33, 45)
SEEDS = tuple(100000 * k + 7 for k in range(1, 49))
METRICAS = ("area", "sigma_x", "sigma_y")


def medir(arquivo):
    with Image.open(arquivo) as image:
        if image.size != (640, 360):
            raise ValueError(f"resolucao invalida: {arquivo}: {image.size}")
        rgb = np.asarray(image.convert("RGB"), dtype=np.int64)
    y, x = np.nonzero(rgb @ np.array([299, 587, 114]) >= 84912)
    if not len(x):
        return (0, None, None)
    return (int(len(x)), float(x.std()), float(y.std()))


def estatistica(valores):
    media = float(np.mean(valores))
    if len(valores) < 2 or not media:
        return media, math.inf
    se = float(np.std(valores, ddof=1)) / math.sqrt(len(valores)) / media
    return media, se


def resumir(raiz, camada, quadro):
    valores = [medir(raiz / f"{camada}_{s}" / f"f{quadro:08d}.png") for s in SEEDS]
    vazias = sum(v[0] == 0 for v in valores)
    print(f"{camada} q{quadro}: mascaras vazias {vazias}/{len(SEEDS)}")
    for i, nome in enumerate(METRICAS):
        amostra = [v[i] for v in valores if v[i] is not None]
        media, se = estatistica(amostra)
        print(f"  {nome}: media {media:.6f}, SE {se:.3%}, n {len(amostra)}")


def main(raiz):
    for camada in CAMADAS:
        for quadro in QUADROS:
            resumir(raiz, camada, quadro)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("uso: medir_sparks.py RAIZ_CAPTURAS")
    main(Path(sys.argv[1]))
