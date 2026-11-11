"""S3: compara areas das duas camadas de VFX_Sparks com a referencia Godot.

Uso: python tools/godot_ref/comparar_sparks.py REF_JSON RUNTIME_CSV
O CSV vem de build/desktop/medir_sparks_runtime 1 144; cada linha tem
camada,seed e as tres areas nos quadros da camada (VFX_Sparks01: q36,q38,q40;
VFX_Sparks02: q16,q32,q38). Falha para referencia malformada, amostra
incompleta, SE Godot > 5% ou razao fora de [0.85, 1.15].
"""
import csv
import json
import math
import statistics
import sys
from pathlib import Path

PREFABS = ("VFX_Sparks01", "VFX_Sparks02")
FRAMES = {"VFX_Sparks01": (36, 38, 40), "VFX_Sparks02": (16, 32, 38)}
SEEDS = tuple(100000 * k + 7 for k in range(1, 145))


def stats(values):
    mean = statistics.mean(values)
    se = statistics.stdev(values) / math.sqrt(len(values)) / mean if mean else math.inf
    return mean, se


def se_within_limit(values):
    n = len(values)
    total = sum(values)
    squares = sum(value * value for value in values)
    return total > 0 and 400 * (n * squares - total * total) <= (n - 1) * total * total


def near(value, expected):
    return type(value) in (int, float) and math.isfinite(value) and abs(value - expected) <= 1e-9


def check_row(row):
    if not isinstance(row, dict):
        raise ValueError("medida malformada")
    prefab, quadro = row.get("prefab"), row.get("quadro")
    if type(quadro) is not int or type(prefab) is not str:
        raise ValueError("tipo de chave invalido")
    key = (prefab, quadro)
    values = row.get("areas")
    if key not in {(name, frame) for name in PREFABS for frame in FRAMES[name]}:
        raise ValueError(f"medida inesperada: {key}")
    if not isinstance(values, list) or len(values) != len(SEEDS):
        raise ValueError(f"areas incompletas: {key}")
    if any(type(value) is not int or value < 0 or value > 230400 for value in values):
        raise ValueError(f"area invalida: {key}")
    mean, se = stats(values)
    if not se_within_limit(values):
        raise ValueError(f"SE Godot > 5%: {key} {se:.3%}")
    if not near(row.get("media"), mean):
        raise ValueError(f"media da fixture inconsistente: {key}")
    if not near(row.get("se_rel"), se):
        raise ValueError(f"SE da fixture inconsistente: {key}")
    return key, values


def read_reference(path):
    ref = json.loads(Path(path).read_text(encoding="utf-8"))
    if not isinstance(ref, dict):
        raise ValueError("referencia deve ser objeto")
    expected = {"godot": "4.7.2-stable", "revisao": 1, "fps": 60,
                "resolucao": [640, 360], "limiar": 60,
                "tolerancia": 0.15, "se_max": 0.05, "seeds": list(SEEDS)}
    for key, value in expected.items():
        actual = ref.get(key)
        if type(actual) is not type(value) or actual != value:
            raise ValueError(f"metadado invalido: {key}")
        if isinstance(value, list) and any(type(x) is not int for x in actual):
            raise ValueError(f"elemento invalido em {key}")
    rows = ref.get("medidas")
    if not isinstance(rows, list) or len(rows) != sum(map(len, FRAMES.values())):
        raise ValueError("numero de medidas invalido")
    data = dict(check_row(row) for row in rows)
    if len(data) != len(rows):
        raise ValueError("medida duplicada")
    return data


def read_runtime(path):
    data = {}
    with Path(path).open(newline="", encoding="utf-8") as stream:
        for row in csv.reader(stream):
            if len(row) != 5 or row[0] not in PREFABS:
                raise ValueError(f"linha CSV invalida: {row}")
            try:
                seed, *areas = map(int, row[1:])
            except ValueError as error:
                raise ValueError(f"numero CSV invalido: {row}") from error
            key = (row[0], seed)
            if seed not in SEEDS or key in data:
                raise ValueError(f"seed duplicada ou invalida: {row}")
            if any(value < 0 or value > 230400 for value in areas):
                raise ValueError(f"area invalida: {row}")
            data[key] = areas
    if len(data) != len(PREFABS) * len(SEEDS):
        raise ValueError(f"amostra runtime incompleta: {len(data)} linhas")
    return data


def compare(reference, runtime):
    ok = True
    for name in PREFABS:
        for index, frame in enumerate(FRAMES[name]):
            godot, se = stats(reference[name, frame])
            ours = statistics.mean(runtime[name, seed][index] for seed in SEEDS)
            ratio = ours / godot
            passed = 0.85 <= ratio <= 1.15
            print(f"{'PASS' if passed else 'FAIL'} {name} q{frame}: nossa {ours:.2f}, "
                  f"Godot {godot:.2f} (SE {se:.3%}), razao {ratio:.3f}")
            ok &= passed
    return ok


def main(reference_path, runtime_path):
    try:
        reference = read_reference(reference_path)
        runtime = read_runtime(runtime_path)
        return 0 if compare(reference, runtime) else 1
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(f"FAIL {error}")
        return 1


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("uso: comparar_sparks.py REF_JSON RUNTIME_CSV")
    raise SystemExit(main(sys.argv[1], sys.argv[2]))
