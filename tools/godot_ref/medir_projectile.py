"""S4: mede a referencia Godot isolada dos quatro prefabs Projectile.

Uso: python tools/godot_ref/medir_projectile.py RAIZ_CAPTURAS [SAIDA_JSON]
Pastas: RAIZ/vfx_Projectile01_Impact_100007/f00000003.png etc.
Contrato revisto com aprovacao do usuario: 96 seeds 100000k+7, quadros 3/8/15,
area da mascara 299R+587G+114B >= 84912, SE relativo <= 5%, razao
runtime/Godot em [0.85,1.15]. Sem todas as pre-condicoes, nao grava JSON.
"""
import json
import math
import os
import sys
from pathlib import Path

import numpy as np
from PIL import Image

PREFABS = ("vfx_Projectile01_Impact", "vfx_Projectile01_Muzzle",
           "vfx_Projectile02_Impact", "vfx_Projectile02_Muzzle")
FRAMES = (3, 8, 15)
SEEDS = tuple(100000 * k + 7 for k in range(1, 97))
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


def measure(root, prefab, frame):
    areas = [area(root / f"{prefab}_{seed}" / f"f{frame:08d}.png") for seed in SEEDS]
    mean = float(np.mean(areas))
    se = float(np.std(areas, ddof=1)) / math.sqrt(len(areas)) / mean if mean else math.inf
    print(f"{prefab} q{frame}: media {mean:.6f}, SE {se:.3%}, zeros {areas.count(0)}/{len(SEEDS)}")
    return {"prefab": prefab, "quadro": frame, "areas": areas,
            "media": mean, "se_rel": se}


def main(root, output=None):
    rows = [measure(root, prefab, frame) for prefab in PREFABS for frame in FRAMES]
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
           "se_max": SE_MAX, "seeds": SEEDS, "medidas": rows}
    Path(output).write_text(json.dumps(ref, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        raise SystemExit("uso: medir_projectile.py RAIZ_CAPTURAS [SAIDA_JSON]")
    main(Path(sys.argv[1]), sys.argv[2] if len(sys.argv) == 3 else None)
