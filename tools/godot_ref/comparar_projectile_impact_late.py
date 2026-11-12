"""Compara o envelope tardio dos impactos Projectile com o Godot 4.7.2.

Uso: python comparar_projectile_impact_late.py REF_JSON RUNTIME_CSV
O CSV vem de medir_projectile_impact_late_runtime 1 144 e contem
prefab,seed,area_q20,area_q25,area_q30. Toda medida deve ter razao entre
0.85 e 1.15, inclusive, e a referencia deve ter SE relativo de no maximo 5%.
"""
import csv
import json
import math
import statistics
import sys
from pathlib import Path

PREFABS = ("vfx_Projectile01_Impact", "vfx_Projectile02_Impact")
FRAMES = (20, 25, 30)
SEEDS = tuple(100000 * k + 7 for k in range(1, 145))


def stats(values):
    mean = statistics.mean(values)
    deviation = statistics.stdev(values)
    se = deviation / math.sqrt(len(values)) / mean if mean else math.inf
    return mean, deviation, se


def se_within_limit(values):
    n = len(values)
    total = sum(values)
    squares = sum(value * value for value in values)
    return total > 0 and 400 * (n * squares - total * total) <= (n - 1) * total * total


def near(value, expected):
    return type(value) in (int, float) and math.isfinite(value) and abs(value - expected) <= 1e-9


def metadata():
    return {"godot": "4.7.2-stable", "revisao": 1, "fps": 60,
            "resolucao": [640, 360], "fundo": [24, 24, 32],
            "limiar_delta": 60, "limiar_ponderado": 84912,
            "se_max": 0.05, "selecao": "ALL", "seeds": list(SEEDS)}


def validate_summary(row, mean, deviation, se):
    key = (row.get("prefab"), row.get("quadro"))
    for name, expected in (("media", mean), ("desvio_padrao", deviation),
                           ("se_rel", se)):
        if not near(row.get(name), expected):
            raise ValueError(f"{name} inconsistente: {key}")
    if type(row.get("mascaras_vazias")) is not int or row["mascaras_vazias"] != 0:
        raise ValueError(f"mascaras_vazias inconsistente: {key}")


def validate_row(row):
    if not isinstance(row, dict):
        raise ValueError("medida malformada")
    prefab, frame = row.get("prefab"), row.get("quadro")
    if type(prefab) is not str or type(frame) is not int:
        raise ValueError("tipo de chave invalido")
    key, values = (prefab, frame), row.get("areas")
    if key not in {(name, item) for name in PREFABS for item in FRAMES}:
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


def validate_rows(rows):
    if not isinstance(rows, list) or len(rows) != len(PREFABS) * len(FRAMES):
        raise ValueError("numero de medidas invalido")
    data = dict(validate_row(row) for row in rows)
    if len(data) != len(rows):
        raise ValueError("medida duplicada")
    return data


def validate_reference(reference):
    if not isinstance(reference, dict):
        raise ValueError("referencia deve ser objeto")
    for key, expected in metadata().items():
        actual = reference.get(key)
        if type(actual) is not type(expected) or actual != expected:
            raise ValueError(f"metadado invalido: {key}")
        if isinstance(expected, list) and any(type(item) is not int for item in actual):
            raise ValueError(f"elemento invalido em {key}")
    return validate_rows(reference.get("medidas"))


def read_reference(path):
    reference = json.loads(Path(path).read_text(encoding="utf-8"))
    return validate_reference(reference)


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
    passed_all = True
    for prefab in PREFABS:
        for index, frame in enumerate(FRAMES):
            godot, _, se = stats(reference[prefab, frame])
            ours = statistics.mean(runtime[prefab, seed][index] for seed in SEEDS)
            ratio = ours / godot
            passed = 0.85 <= ratio <= 1.15
            print(f"{'PASS' if passed else 'FAIL'} {prefab} q{frame}: nossa {ours:.2f}, "
                  f"Godot {godot:.2f} (SE {se:.3%}), razao {ratio:.3f}")
            passed_all &= passed
    return passed_all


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
        raise SystemExit("uso: comparar_projectile_impact_late.py REF_JSON RUNTIME_CSV")
    raise SystemExit(main(sys.argv[1], sys.argv[2]))
