"""MF1: fidelidade do AoE01 contra o Godot 4.7.2 em três subitens (b, c, d), com os quadros gravados dos dois lados.

Parâmetros FIXADOS em 2026-11-09, ANTES de medir, e não alterados depois de ver os números (constantes abaixo):
  luma L = 0,299 R + 0,587 G + 0,114 B (0..255, PNG sRGB como gravado); L_fundo = luma de (24, 24, 32).
  Área A = pixels com L >= L_fundo + 60. Seeds s_k = 100000 k + 7, k = 1..24, dos dois lados (Godot: use_fixed_seed =
  true, seed = s; nosso: "seed": s no JSON do efeito). Por quadro, Ā = média das 24 áreas de cada lado; critério
  |Ā_nossa/Ā_godot - 1| <= 0,15; pré-condição: erro-padrão relativo do Godot (DP amostral / sqrt(24) / Ā_godot) <= 5%,
  senão o quadro sai como "não mensurável com 24 seeds" (nada é afrouxado). Ā_godot = 0 também é "não mensurável".
  Subitem b: camada Cylinder isolada, quadros 27, 28 e 29.
  Subitem c: camadas ImpactFlare, ImpactParticles e ShockwaveGround, cada uma isolada, quadros 35, 40 e 45.
  Subitem d: AoE01 inteiro, quadro 45, as mesmas 24 seeds s_k; por seed, cor média RGB dos pixels com
  L >= L_fundo + 20, cada lado com a própria máscara; de cada lado, média das 24 cores médias; critério: diferença
  <= 6 em cada canal (máscara vazia em alguma seed de algum lado: "não mensurável"). Até 2026-11-10 o d usava só a
  seed 1; critério trocado de seed 1 para média de 24 seeds por decisão do usuário, após ver a variação entre seeds
  (ver tests/fixtures/godot_ref/LEIAME.txt). Limiar (+20) e tolerância (6) não mudaram.
Pastas: <raiz>/<camada>_<seed>/f%08d.png (o --write-movie <pasta>/f.png do Godot e o tools/godot_ref/dump_aoe gravam
  esses nomes); camada ALL = AoE01 inteiro. Godot: RunRef ... -- AoE01 <camada> <seed> (ALL não filtra os filhos).
Uso: python tools/godot_ref/comparar_aoe.py <raiz_godot> <raiz_nossa>
Saída: 0 = todos os quadros medidos e aprovados; 1 = algum quadro mensurável falhou; 2 = nenhum falhou, mas algum
  ficou "não mensurável" (não conta como aprovado).
Aritmética exata, para os limites serem inclusivos de fato: luma em milésimos inteiros (299 R + 587 G + 114 B) e
  médias, razão, SE e diferença de cor em Fraction (em float, abs(85/100 - 1) <= 0.15 dá False).
"""
import math
import statistics
import sys
from fractions import Fraction
from pathlib import Path

import numpy as np
from PIL import Image

L_FUNDO = 299 * 24 + 587 * 24 + 114 * 32  # luma de (24, 24, 32) em milésimos
LIMIAR_AREA = 60
LIMIAR_COR = 20
TOLERANCIA = Fraction("0.15")
SE_MAX = Fraction("0.05")
TOL_COR = 6
SEEDS = [100000 * k + 7 for k in range(1, 25)]
SUBITENS_AREA = [("b", "Cylinder", [27, 28, 29]), ("c", "ImpactFlare", [35, 40, 45]),
                 ("c", "ImpactParticles", [35, 40, 45]), ("c", "ShockwaveGround", [35, 40, 45])]
SUBITEM_COR = ("d", "ALL", 45)
OK, FALHA, NAO_MENSURAVEL = "aprovado", "FALHA", "não mensurável"


def ler(arquivo):
    return np.asarray(Image.open(arquivo).convert("RGB"), dtype=np.int64)


def luma(rgb):
    """Luma em milésimos (inteiro exato)."""
    return 299 * rgb[..., 0] + 587 * rgb[..., 1] + 114 * rgb[..., 2]


def area(arquivo):
    return int((luma(ler(arquivo)) >= L_FUNDO + 1000 * LIMIAR_AREA).sum())


def cor_media(arquivo):
    """Média exata (Fraction) de R, G e B dos pixels com luma >= fundo + 20; None se a máscara é vazia."""
    rgb = ler(arquivo)
    m = luma(rgb) >= L_FUNDO + 1000 * LIMIAR_COR
    n = int(m.sum())
    return [Fraction(int(s), n) for s in rgb[m].sum(axis=0)] if n else None


def fmt(v):
    return "(" + ", ".join(f"{float(x):.2f}" for x in v) + ")"


def veredito_area(nossas, godot):
    """(veredito, texto) de um quadro a partir das áreas por seed dos dois lados, em aritmética exata."""
    mn, mg = Fraction(sum(nossas), len(nossas)), Fraction(sum(godot), len(godot))
    if mg == 0:
        return NAO_MENSURAVEL, f"média nossa {float(mn):.2f} | média Godot 0 (não mensurável)"
    se2 = statistics.variance([Fraction(a) for a in godot]) / len(godot) / mg ** 2  # SE relativo ao quadrado
    razao = mn / mg
    texto = (f"média nossa {float(mn):.2f} | média Godot {float(mg):.2f} (SE {math.sqrt(se2):.2%}) | "
             f"razão {float(razao):.3f} (aceita 1 ± {float(TOLERANCIA)})")
    if se2 > SE_MAX ** 2:
        return NAO_MENSURAVEL, texto + f" | SE > {float(SE_MAX):.0%}: não mensurável com {len(godot)} seeds"
    return (OK if abs(razao - 1) <= TOLERANCIA else FALHA), texto


def areas(raiz, camada, q):
    return [area(Path(raiz) / f"{camada}_{s}" / f"f{q:08d}.png") for s in SEEDS]


def medir_area(raiz_g, raiz_n, camada, q):
    return veredito_area(areas(raiz_n, camada, q), areas(raiz_g, camada, q))


def cor_seeds(raiz):
    """Média exata das cores médias das 24 seeds (quadro do subitem d); None se a máscara é vazia em alguma seed."""
    _, camada, q = SUBITEM_COR
    cores = [cor_media(Path(raiz) / f"{camada}_{s}" / f"f{q:08d}.png") for s in SEEDS]
    if None in cores:
        return None
    return [sum(canal) / len(cores) for canal in zip(*cores)]


def medir_cor(raiz_g, raiz_n):
    cn, cg = cor_seeds(raiz_n), cor_seeds(raiz_g)
    if cn is None or cg is None:
        return NAO_MENSURAVEL, "máscara da cor vazia em alguma seed de um dos lados (não mensurável)"
    d = [abs(a - b) for a, b in zip(cn, cg)]
    texto = (f"cor nossa {fmt(cn)} | cor Godot {fmt(cg)} | diferença {fmt(d)} (aceita <= {TOL_COR}) | "
             f"{len(SEEDS)} seeds: {', '.join(str(s) for s in SEEDS)}")
    return (OK if all(x <= TOL_COR for x in d) else FALHA), texto


def main(argv):
    if len(argv) != 2:
        sys.exit("uso: python tools/godot_ref/comparar_aoe.py <raiz_godot> <raiz_nossa>")
    raiz_g, raiz_n = argv
    vereditos = []
    for sub, camada, quadros in SUBITENS_AREA:
        for q in quadros:
            v, texto = medir_area(raiz_g, raiz_n, camada, q)
            print(f"{sub} {camada} q{q}: {texto} -> {v}")
            vereditos.append(v)
    v, texto = medir_cor(raiz_g, raiz_n)
    print(f"d AoE01 q{SUBITEM_COR[2]} (média de {len(SEEDS)} seeds): {texto} -> {v}")
    vereditos.append(v)
    return 1 if FALHA in vereditos else 2 if NAO_MENSURAVEL in vereditos else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
