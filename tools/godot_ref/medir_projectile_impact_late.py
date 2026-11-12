"""Mede o envelope tardio dos impactos Projectile no Godot 4.7.2.

Uso: medir_projectile_impact_late.py reference RAIZ [SAIDA_JSON]
      medir_projectile_impact_late.py diagnostic RAIZ SAIDA_MD
Capturas: RAIZ/<prefab>_<selecao>_<seed>/f00000020.png.
"""
import json
import math
import os
import statistics
import sys
from pathlib import Path

import numpy as np
from PIL import Image

PREFABS = ("vfx_Projectile01_Impact", "vfx_Projectile02_Impact")
FRAMES = (20, 25, 30)
SEEDS = tuple(100000 * k + 7 for k in range(1, 145))
CONTROL_SEEDS = (SEEDS[0], SEEDS[71], SEEDS[-1])
SE_MAX = 0.05
LUMA_THRESHOLD = 84912
NODES = {
    PREFABS[0]: ("Flash", "Shockwave", "BeamDark", "ImpactMarkBright",
                 "ImpactMarkDark", "ImpactParticlesBright",
                 "ImpactParticlesDark", "Fire"),
    PREFABS[1]: ("Flash", "Shockwave", "BeamDark", "ImpactMarkBright",
                 "ImpactMarkDark", "ImpactParticlesBright1",
                 "ImpactParticlesBright2", "ImpactParticlesDark", "ImpactBeam"),
}


def area(path):
    with Image.open(path) as image:
        if image.size != (640, 360):
            raise ValueError(f"resolucao invalida: {path}: {image.size}")
        rgb = np.asarray(image.convert("RGB"), dtype=np.int64)
    return int((rgb @ np.array([299, 587, 114]) >= LUMA_THRESHOLD).sum())


def capture_dir(root, prefab, selection, seed):
    return root / f"{prefab}_{selection}_{seed}"


def read_areas(root, prefab, selection, seeds):
    return {frame: [area(capture_dir(root, prefab, selection, seed) /
                         f"f{frame:08d}.png") for seed in seeds]
            for frame in FRAMES}


def stats(values):
    mean = statistics.mean(values)
    deviation = statistics.stdev(values)
    se = deviation / math.sqrt(len(values)) / mean if mean else math.inf
    return mean, deviation, se


def summarize(prefab, selection, frame, values):
    mean, deviation, se = stats(values)
    print(f"{prefab}/{selection} q{frame}: media {mean:.6f}, "
          f"s {deviation:.6f}, SE {se:.3%}, zeros {values.count(0)}/{len(values)}")
    row = {"prefab": prefab, "quadro": frame, "areas": values,
           "media": mean, "desvio_padrao": deviation, "se_rel": se,
           "mascaras_vazias": values.count(0)}
    if selection != "ALL":
        row["no"] = selection
    return row


def measure_reference(root):
    rows = []
    for prefab in PREFABS:
        measured = read_areas(root, prefab, "ALL", SEEDS)
        rows.extend(summarize(prefab, "ALL", frame, measured[frame])
                    for frame in FRAMES)
    validate_rows(rows)
    return rows


def measure_diagnostic(root):
    rows = []
    for prefab in PREFABS:
        for node in NODES[prefab]:
            measured = read_areas(root, prefab, node, CONTROL_SEEDS)
            rows.extend(summarize(prefab, node, frame, measured[frame])
                        for frame in FRAMES)
    return rows


def se_within_limit(values):
    n = len(values)
    total = sum(values)
    squares = sum(value * value for value in values)
    return total > 0 and 400 * (n * squares - total * total) <= (n - 1) * total * total


def near(value, expected):
    return type(value) in (int, float) and math.isfinite(value) and abs(value - expected) <= 1e-9


def validate_row(row):
    if not isinstance(row, dict):
        raise ValueError("medida malformada")
    key = (row.get("prefab"), row.get("quadro"))
    values = row.get("areas")
    if key not in {(prefab, frame) for prefab in PREFABS for frame in FRAMES}:
        raise ValueError(f"medida inesperada: {key}")
    if not isinstance(values, list) or len(values) != len(SEEDS):
        raise ValueError(f"areas incompletas: {key}")
    if any(type(value) is not int or value <= 0 or value > 230400 for value in values):
        raise ValueError(f"mascara vazia ou area invalida: {key}")
    mean, deviation, se = stats(values)
    if not se_within_limit(values):
        raise ValueError(f"SE Godot > 5%: {key} {se:.3%}")
    validate_summary(row, mean, deviation, se)
    return key, values


def validate_summary(row, mean, deviation, se):
    key = (row.get("prefab"), row.get("quadro"))
    for name, expected in (("media", mean), ("desvio_padrao", deviation),
                           ("se_rel", se)):
        if not near(row.get(name), expected):
            raise ValueError(f"{name} inconsistente: {key}")
    if row.get("mascaras_vazias") != 0:
        raise ValueError(f"mascaras_vazias inconsistente: {key}")


def validate_rows(rows):
    if not isinstance(rows, list) or len(rows) != len(PREFABS) * len(FRAMES):
        raise ValueError("numero de medidas invalido")
    data = dict(validate_row(row) for row in rows)
    if len(data) != len(rows):
        raise ValueError("medida duplicada")
    return data


def metadata():
    return {"godot": "4.7.2-stable", "revisao": 1, "fps": 60,
            "resolucao": [640, 360], "fundo": [24, 24, 32],
            "limiar_delta": 60, "limiar_ponderado": LUMA_THRESHOLD,
            "se_max": SE_MAX, "selecao": "ALL", "seeds": list(SEEDS)}


def validate_reference(reference):
    if not isinstance(reference, dict):
        raise ValueError("referencia deve ser objeto")
    for key, expected in metadata().items():
        actual = reference.get(key)
        if type(actual) is not type(expected) or actual != expected:
            raise ValueError(f"metadado invalido: {key}")
        if isinstance(expected, list) and any(type(x) is not int for x in actual):
            raise ValueError(f"elemento invalido em {key}")
    return validate_rows(reference.get("medidas"))


def write_reference(rows, output):
    if os.environ.get("VFX_UPDATE_BASELINE") != "1":
        raise SystemExit("VFX_UPDATE_BASELINE=1 obrigatorio para gravar referencia")
    reference = metadata() | {"medidas": rows}
    validate_reference(reference)
    compact = json.dumps(reference, ensure_ascii=False, separators=(",", ":"))
    Path(output).write_text(compact + "\n", encoding="utf-8")


def diagnostic_markdown(rows):
    lines = ["# Diagnostico tardio por no", "",
             "Triagem nas seeds canonicas de controle 100007, 7200007 e 14400007.",
             "`extinto` significa area zero nas tres seeds e nos tres quadros; nao e prova universal.", "",
             "| Prefab | No | q20 | q25 | q30 | Classificacao |",
             "|---|---|---:|---:|---:|---|"]
    for prefab in PREFABS:
        for node in NODES[prefab]:
            selected = [row for row in rows if row["prefab"] == prefab and row["no"] == node]
            cells = [f'{row["media"]:.2f} ({row["mascaras_vazias"]}/3 zero)' for row in selected]
            active = [f'q{row["quadro"]}' for row in selected if row["mascaras_vazias"] < 3]
            status = "residual " + ", ".join(active) if active else "extinto"
            lines.append(f"| {prefab} | {node} | {' | '.join(cells)} | {status} |")
    return "\n".join(lines) + "\n"


def run(mode, root, output=None):
    if mode == "reference":
        rows = measure_reference(root)
        if output is not None:
            write_reference(rows, output)
        return
    if mode != "diagnostic" or output is None:
        raise SystemExit("modo diagnostic exige SAIDA_MD")
    rows = measure_diagnostic(root)
    Path(output).write_text(diagnostic_markdown(rows), encoding="utf-8")


if __name__ == "__main__":
    if len(sys.argv) not in (3, 4):
        raise SystemExit("uso: medir_projectile_impact_late.py reference|diagnostic RAIZ [SAIDA]")
    run(sys.argv[1], Path(sys.argv[2]), sys.argv[3] if len(sys.argv) == 4 else None)
