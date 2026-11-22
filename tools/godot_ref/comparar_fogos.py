"""Compara metricas de fogos_artificio_3d (runtime C99) contra a referencia Godot 4.7.2.

Uso: python tools/godot_ref/comparar_fogos.py REF_JSON RUNTIME_CSV
Cada linha do CSV vem de build/desktop/medir_fogos_runtime 1 24:
efeito,seed,quadro,area,cx,cy,r,g,b.
Falha para referencia malformada, amostra incompleta, SE Godot > 5%,
razao de area fora de [0.85, 1.15], centroide > 6 px ou RGB > 12 por canal.
"""
import csv
import json
import math
import statistics
import sys
from pathlib import Path

FRAMES = (12, 28, 42, 58)
SEEDS = tuple(100000 * k + 7 for k in range(1, 25))


def stats(values):
    """Media e erro-padrao relativo de uma lista de areas."""
    mean = statistics.mean(values)
    se = statistics.stdev(values) / math.sqrt(len(values)) / mean if mean else math.inf
    return mean, se


def near(value, expected):
    """Confere igualdade numerica estrita sem aceitar bool/NaN/Inf."""
    return type(value) in (int, float) and math.isfinite(value) and abs(value - expected) <= 1e-9


def check_row(row):
    """Valida uma entrada de quadro da fixture de referencia."""
    if not isinstance(row, dict):
        raise ValueError("medida malformada")
    quadro = row.get("quadro")
    if type(quadro) is not int or quadro not in FRAMES:
        raise ValueError(f"quadro invalido: {quadro}")
    values = row.get("areas")
    if not isinstance(values, list) or len(values) != len(SEEDS):
        raise ValueError(f"areas incompletas: q{quadro}")
    if any(type(v) is not int or v < 0 or v > 230400 for v in values):
        raise ValueError(f"area invalida: q{quadro}")
    mean, se = stats(values)
    if se > 0.05:
        raise ValueError(f"SE Godot > 5%: q{quadro} {se:.3%}")
    if not near(row.get("media"), mean) or not near(row.get("se_rel"), se):
        raise ValueError(f"resumo inconsistente: q{quadro}")
    return quadro, {"media": mean, "se": se, "centroide": row["centroide"], "rgb": row["rgb"]}


def read_reference(path):
    """Le e valida todos os metadados e medidas da fixture JSON."""
    ref = json.loads(Path(path).read_text(encoding="utf-8"))
    expected = {
        "godot": "4.7.2-stable", "revisao": 1, "efeito": "fogos_artificio_3d",
        "fps": 60, "resolucao": [640, 360], "limiar": 60,
        "tolerancia_area": 0.15, "tolerancia_centroide": 6.0, "tolerancia_rgb": 12.0,
        "se_max": 0.05, "seeds": list(SEEDS),
    }
    for k, v in expected.items():
        if type(ref.get(k)) is not type(v) or ref.get(k) != v:
            raise ValueError(f"metadado invalido: {k}")
    rows = ref.get("medidas")
    if not isinstance(rows, list) or len(rows) != len(FRAMES):
        raise ValueError("numero de medidas invalido")
    data = dict(check_row(r) for r in rows)
    if len(data) != len(FRAMES):
        raise ValueError("quadro duplicado")
    return data


def read_runtime(path):
    """Le o CSV do runtime garantindo todas as 24 seeds em todos os quadros."""
    by_frame = {q: {} for q in FRAMES}
    with Path(path).open(encoding="utf-8", newline="") as f:
        for row in csv.reader(f):
            if len(row) != 9 or row[0] != "fogos_artificio_3d":
                raise ValueError(f"linha CSV invalida: {row}")
            seed, q = int(row[1]), int(row[2])
            if q not in by_frame or seed not in SEEDS:
                raise ValueError(f"chave inesperada: seed={seed} q={q}")
            if seed in by_frame[q]:
                raise ValueError(f"seed duplicada: seed={seed} q={q}")
            by_frame[q][seed] = (int(row[3]), float(row[4]), float(row[5]),
                                 float(row[6]), float(row[7]), float(row[8]))
    for q in FRAMES:
        if len(by_frame[q]) != len(SEEDS):
            raise ValueError(f"amostra runtime incompleta: q{q}")
    return by_frame


def evaluate_frame(q, ref_q, rt_q):
    """Compara area, centroide e RGB medio de um quadro."""
    vals = list(rt_q.values())
    r_area = statistics.mean(v[0] for v in vals)
    ratio = r_area / ref_q["media"]
    rcx = statistics.mean(v[1] for v in vals)
    rcy = statistics.mean(v[2] for v in vals)
    dc = math.hypot(rcx - ref_q["centroide"][0], rcy - ref_q["centroide"][1])
    drgb = [abs(statistics.mean(v[3 + i] for v in vals) - ref_q["rgb"][i]) for i in range(3)]
    ok = abs(ratio - 1.0) <= 0.15 and dc <= 6.0 and max(drgb) <= 12.0
    tag = "PASS" if ok else "FAIL"
    print(f"{tag} fogos_artificio_3d q{q} razao={ratio:.4f} dC={dc:.2f}px dRGB=({drgb[0]:.1f},{drgb[1]:.1f},{drgb[2]:.1f})")
    return ok


def main(ref_path, csv_path):
    """Executa a comparacao completa e devolve 0 se todos os quadros passarem."""
    try:
        ref = read_reference(ref_path)
        rt = read_runtime(csv_path)
    except ValueError as err:
        print(f"FAIL {err}")
        return 1
    ok = True
    for q in FRAMES:
        ok &= evaluate_frame(q, ref[q], rt[q])
    return 0 if ok else 1


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(2)
    sys.exit(main(sys.argv[1], sys.argv[2]))
