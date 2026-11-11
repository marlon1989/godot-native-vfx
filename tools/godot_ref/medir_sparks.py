"""Mede a referencia Godot 4.7.2 isolada das duas camadas de VFX_Sparks.

Uso: python tools/godot_ref/medir_sparks.py RAIZ_CAPTURAS [SAIDA_JSON]
Pastas: RAIZ/VFX_Sparks01_100007/f00000036.png etc.
Contrato: 144 seeds 100000k+7, VFX_Sparks01 nos quadros 36/38/40,
VFX_Sparks02 nos quadros 16/32/38. Area da mascara 299R+587G+114B >= 84912,
SE relativo <= 5%, razao runtime/Godot em [0.85, 1.15].
Sem todas as pre-condicoes satisfeitas, nao grava JSON.
"""
import json
import math
import os
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image

PREFABS = ("VFX_Sparks01", "VFX_Sparks02")
FRAMES = {
    "VFX_Sparks01": (36, 38, 40),
    "VFX_Sparks02": (16, 32, 38),
}
SEEDS = tuple(100000 * k + 7 for k in range(1, 145))
SE_MAX = 0.05


def se_within_limit(values):
    n = len(values)
    total = sum(values)
    squares = sum(value * value for value in values)
    return total > 0 and 400 * (n * squares - total * total) <= (n - 1) * total * total


def area(path):
    with Image.open(path) as image:
        if image.size != (640, 360):
            raise ValueError(f"resolucao invalida: {path}: {image.size}")
        rgb = np.asarray(image.convert("RGB"), dtype=np.int64)
    return int((rgb @ np.array([299, 587, 114]) >= 84912).sum())


def measure(root, prefab, frame, pool=None):
    paths = [root / f"{prefab}_{seed}" / f"f{frame:08d}.png" for seed in SEEDS]
    if pool is not None:
        areas = list(pool.map(area, paths))
    else:
        areas = [area(p) for p in paths]
    mean = float(np.mean(areas))
    se = float(np.std(areas, ddof=1)) / math.sqrt(len(areas)) / mean if mean else math.inf
    print(f"{prefab} q{frame:02d}: media {mean:.6f}, SE {se:.3%}, zeros {areas.count(0)}/{len(SEEDS)}")
    return {"prefab": prefab, "quadro": frame, "areas": areas,
            "media": mean, "se_rel": se}


def main(root, output=None):
    with ThreadPoolExecutor(max_workers=16) as pool:
        rows = [measure(root, prefab, frame, pool)
                for prefab in PREFABS for frame in FRAMES[prefab]]
    bad = [(row["prefab"], row["quadro"]) for row in rows
           if not se_within_limit(row["areas"])]
    if bad:
        raise SystemExit(f"FAIL pre-condicao SE relativo Godot > 5%: {bad}; referencia nao gravada")
    if output is None:
        return
    if os.environ.get("VFX_UPDATE_BASELINE") != "1":
        raise SystemExit("VFX_UPDATE_BASELINE=1 obrigatorio para gravar referencia")
    ref = {"godot": "4.7.2-stable", "revisao": 1, "fps": 60,
           "resolucao": [640, 360], "limiar": 60, "tolerancia": 0.15,
           "se_max": SE_MAX, "seeds": list(SEEDS), "medidas": rows}
    Path(output).write_text(json.dumps(ref, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"Referencia gravada com sucesso em {output}")


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        raise SystemExit("uso: medir_sparks.py RAIZ_CAPTURAS [SAIDA_JSON]")
    main(Path(sys.argv[1]), sys.argv[2] if len(sys.argv) == 3 else None)
