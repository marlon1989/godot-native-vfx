"""Faíscas do AoE01: mede a área do traço nos quadros do Godot (RunRef ... -- AoE01 AnticipationParticles <seed>)
para as 48 seeds s_k = 100000 k + 7 (k = 1..48) e escreve tests/fixtures/godot_ref/faiscas.json.

Métrica (a mesma que tests/test_godot_faiscas.c implementa em C, de forma independente):
  luma L = 0.299 R + 0.587 G + 0.114 B (0..255, PNG sRGB como gravado); L_fundo = luma de (24, 24, 32);
  M = pixels com L >= L_fundo + LIMIAR; A = |M|; P = pixels de M com algum vizinho-4 fora de M (fora da imagem
  conta como fora); largura = 2A/P (só informação).
Revisão 5 (2026-11-09), parâmetros FIXADOS antes de medir as 48 seeds e não alterados depois de ver os números:
  igual à revisão 4, mas com seeds k = 1..48 (as 24 da revisão 4 mais 24) e quadros 25, 33 e 38; estatística =
  média das 48 áreas; mesmo critério (0,15) e mesma pré-condição SE = DP / sqrt(48) / Ā_godot <= 5% em cada quadro.
  Motivo: a cauda (q35+) não cabia na revisão 4 porque com 24 seeds o SE do Godot passava de 5% (q38: 5,5%
  [measured 2026-11-09]); com o dobro de seeds o SE cai por sqrt(2). q38 cobre a cauda que o Lote AoE-F1 corrigiu
  (antes dele a razão era ~1,6 no harness de rascunho). q40 ficou de fora por não ter SE conhecido antes de medir.
Revisão 4 (2026-11-07), substituída pela 5, parâmetros FIXADOS antes de medir e não alterados depois de ver os números:
  seeds s_k = 100000 k + 7, k = 1..24 (100007, 200007, ..., 2400007), dos dois lados (Godot: use_fixed_seed = true,
  seed = s; nosso: "seed": s no JSON do efeito); quadros 25 e 33; limiar 60; estatística = média das 24 áreas por
  quadro (Ā_nossa e Ā_godot); critério |Ā_nossa/Ā_godot - 1| <= 0,15 em cada quadro;
  pré-condição: erro-padrão relativo do Godot SE = DP amostral / sqrt(24) / Ā_godot <= 5% em cada quadro; se passar,
  o script sai com erro e o teste não é escrito.
  Motivo: no Godot 4.7.2 seeds vizinhas não são independentes (o start() do shader usa hash(NUMBER + 1 + RANDOM_SEED),
  então a partícula n com seed s+1 sorteia o mesmo que a partícula n+1 com seed s) e as 12 seeds da revisão 3 valiam
  uma amostra só [measured 2026-11-07, investigação fora do oráculo]: IoU entre seeds vizinhas 0,68-0,72 contra
  0,05-0,18 com seeds espaçadas; DP da área do Godot no q25 15 com seeds 1-12 e 62 com seeds espaçadas.
Revisão 3 (2026-11-07), substituída pela 4:
  seeds 1 a 12 dos dois lados (Godot: use_fixed_seed = true, seed = s; nosso: "seed": s no JSON do efeito);
  quadros 25 e 33; limiar 60; estatística = média das 12 áreas por quadro (Ā_nossa e Ā_godot);
  critério |Ā_nossa/Ā_godot - 1| <= 0,15 em cada quadro;
  pré-condição: erro-padrão relativo do Godot SE = DP amostral / sqrt(12) / Ā_godot <= 5% em cada quadro; se passar,
  o script sai com erro e o teste não é escrito.
  Motivo: com uma seed só (revisão 2) a razão de área ia de 0,58 a 1,08 só trocando a seed.
Revisão 2 (2026-11-07): critério |A_nossa/A_godot - 1| <= 20% com a seed 1 só; a largura ficou só como informação,
porque 2A/P dá 2,0 tanto para traço de 1 px quanto de 2 px.
LIMIAR = 60, não 40: com 40 o halo azul do glow entra em M quando as faíscas se juntam (q28-q31: largura 4,1-5,5
contra 2,8 com 60), enquanto de 60 a 100 A muda menos de 2% (platô do núcleo do traço) [measured 2026-11-07].
QUADROS = 25 e 33: q25 é onde o AoE01 diverge; q45 trocado por q33 porque no Godot a última faísca some antes de q45
(q45: A = 0; o emissor dura 0,4 s e cada faísca 0,4 s); q33 é o último quadro com A >= 300 [measured 2026-11-07].
Uso: python tools/godot_ref/medir_faiscas.py <pasta_s1> ... <pasta_s24> > tests/fixtures/godot_ref/faiscas.json
     (a pasta k tem f00000000.png, ... do --write-movie <pasta>/f.png com a seed s_k; sai com erro se SE > 5%)
"""
import json
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image

LIMIAR = 60
QUADROS = [25, 33, 38]
SEEDS = [100000 * k + 7 for k in range(1, 49)]
TOLERANCIA = 0.15
SE_MAX = 0.05
L_FUNDO = 0.299 * 24 + 0.587 * 24 + 0.114 * 32


def medir(arquivo):
    rgb = np.asarray(Image.open(arquivo).convert("RGB"), dtype=np.float64)
    luma = 0.299 * rgb[..., 0] + 0.587 * rgb[..., 1] + 0.114 * rgb[..., 2]
    m = luma >= L_FUNDO + LIMIAR
    p = np.pad(m, 1, constant_values=False)
    interior = p[:-2, 1:-1] & p[2:, 1:-1] & p[1:-1, :-2] & p[1:-1, 2:]
    a, per = int(m.sum()), int((m & ~interior).sum())
    return {"A": a, "P": per, "largura": round(2 * a / per, 4) if per else 0.0}


def resumir(q, pastas):
    por_seed = [{"seed": s, **medir(Path(p) / f"f{q:08d}.png")} for s, p in zip(SEEDS, pastas)]
    areas = [m["A"] for m in por_seed]
    media = sum(areas) / len(areas)
    dp = math.sqrt(sum((a - media) ** 2 for a in areas) / (len(areas) - 1))
    se_rel = dp / math.sqrt(len(areas)) / media if media else math.inf
    return {"quadro": q, "areas": areas, "media": round(media, 4), "dp": round(dp, 4),
            "se_rel": round(se_rel, 5), "por_seed": por_seed}


def main(pastas):
    if len(pastas) != len(SEEDS):
        sys.exit(f"esperava {len(SEEDS)} pastas (seeds {SEEDS[0]} a {SEEDS[-1]}), recebeu {len(pastas)}")
    medidas = [resumir(q, pastas) for q in QUADROS]
    for m in medidas:
        sys.stderr.write(f"q{m['quadro']}: áreas {m['areas']} média {m['media']} DP {m['dp']} SE {m['se_rel']:.2%}\n")
    ruins = [m["quadro"] for m in medidas if m["se_rel"] > SE_MAX]
    if ruins:
        sys.exit(f"erro-padrão relativo do Godot > 5% nos quadros {ruins}: não escreva o teste")
    saida = {"godot": "4.7.2-stable", "fps": 60, "cena": "RunRef -- AoE01 AnticipationParticles <seed>", "revisao": 5,
             "criterio": "media_area_48_seeds_espacadas", "limiar": LIMIAR, "seeds": SEEDS, "tolerancia": TOLERANCIA,
             "se_max": SE_MAX, "medidas": medidas}
    sys.stdout.write(json.dumps(saida, indent=2, ensure_ascii=False) + "\n")


if __name__ == "__main__":
    main(sys.argv[1:])
