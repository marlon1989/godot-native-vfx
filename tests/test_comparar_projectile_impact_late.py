"""Testes do comparador estrito do envelope tardio dos impactos Projectile."""
import contextlib
import csv
import io
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools" / "godot_ref"))
import comparar_projectile_impact_late as comparator

PREFABS = ("vfx_Projectile01_Impact", "vfx_Projectile02_Impact")
FRAMES = (20, 25, 30)
SEEDS = tuple(100000 * k + 7 for k in range(1, 145))


def valid_reference():
    measures = [{"prefab": prefab, "quadro": frame, "areas": [100] * 144,
                 "media": 100.0, "desvio_padrao": 0.0, "se_rel": 0.0,
                 "mascaras_vazias": 0}
                for prefab in PREFABS for frame in FRAMES]
    return {"godot": "4.7.2-stable", "revisao": 1, "fps": 60,
            "resolucao": [640, 360], "fundo": [24, 24, 32],
            "limiar_delta": 60, "limiar_ponderado": 84912,
            "se_max": 0.05, "selecao": "ALL", "seeds": list(SEEDS),
            "medidas": measures}


class ComparatorTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.ref_path = Path(tmp.name) / "reference.json"
        self.csv_path = Path(tmp.name) / "runtime.csv"
        self.reference = valid_reference()
        self.rows = [[name, seed, 100, 100, 100]
                     for name in PREFABS for seed in SEEDS]

    def run_comparator(self):
        self.ref_path.write_text(json.dumps(self.reference), encoding="utf-8")
        with self.csv_path.open("w", newline="", encoding="utf-8") as stream:
            csv.writer(stream).writerows(self.rows)
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            code = comparator.main(self.ref_path, self.csv_path)
        return code, output.getvalue()

    def assert_failure(self, text):
        code, output = self.run_comparator()
        self.assertEqual(code, 1, output)
        self.assertIn(text, output)

    def test_contract_is_exact(self):
        self.assertEqual(comparator.PREFABS, PREFABS)
        self.assertEqual(comparator.FRAMES, FRAMES)
        self.assertEqual(comparator.SEEDS, SEEDS)

    def test_identical_areas_pass_all_six_measurements(self):
        code, output = self.run_comparator()
        self.assertEqual(code, 0, output)
        self.assertEqual(output.count("PASS"), 6)

    def test_committed_reference_is_valid(self):
        path = Path(__file__).resolve().parents[1] / "tests/fixtures/godot_ref/projectile_impact_late.json"
        reference = json.loads(path.read_text(encoding="utf-8"))
        self.assertEqual(len(comparator.validate_reference(reference)), 6)

    def test_ratio_boundaries_are_inclusive(self):
        for value, passes in ((84, False), (85, True), (115, True), (116, False)):
            with self.subTest(value=value):
                for row in self.rows:
                    if row[0] == PREFABS[0]:
                        row[2] = value
                self.assertEqual(self.run_comparator()[0], 0 if passes else 1)

    def test_later_frames_use_their_own_columns(self):
        for row in self.rows:
            if row[0] == PREFABS[1]:
                row[3], row[4] = 84, 116
        code, output = self.run_comparator()
        self.assertEqual(code, 1, output)
        self.assertIn(f"PASS {PREFABS[1]} q20", output)
        self.assertIn(f"FAIL {PREFABS[1]} q25", output)
        self.assertIn(f"FAIL {PREFABS[1]} q30", output)

    def test_missing_runtime_seed_fails(self):
        self.rows.pop()
        self.assert_failure("amostra runtime incompleta")

    def test_duplicate_runtime_seed_fails(self):
        self.rows.append(list(self.rows[0]))
        self.assert_failure("seed duplicada ou invalida")

    def test_runtime_seed_outside_contract_fails(self):
        self.rows[0][1] = 7
        self.assert_failure("seed duplicada ou invalida")

    def test_runtime_row_with_extra_column_fails(self):
        self.rows[0].append(100)
        self.assert_failure("linha CSV invalida")

    def test_runtime_nan_and_malformed_values_fail(self):
        for value in ("NaN", "1.5", "texto"):
            with self.subTest(value=value):
                self.rows[0][2] = value
                self.assert_failure("numero CSV invalido")

    def test_runtime_invalid_areas_fail(self):
        for value in (-1, 230401):
            with self.subTest(value=value):
                self.rows[0][2] = value
                self.assert_failure("area invalida")

    def test_changed_metadata_fails(self):
        self.reference["limiar_ponderado"] = 84913
        self.assert_failure("metadado invalido: limiar_ponderado")

    def test_boolean_metadata_fails(self):
        self.reference["revisao"] = True
        self.assert_failure("metadado invalido: revisao")

    def test_float_seed_metadata_fails(self):
        self.reference["seeds"][0] = float(SEEDS[0])
        self.assert_failure("elemento invalido em seeds")

    def test_nonobject_reference_fails_cleanly(self):
        self.reference = []
        self.assert_failure("referencia deve ser objeto")

    def test_malformed_measurement_fails(self):
        self.reference["medidas"][0] = []
        self.assert_failure("medida malformada")

    def test_missing_measurement_fails(self):
        self.reference["medidas"].pop()
        self.assert_failure("numero de medidas invalido")

    def test_duplicate_measurement_fails(self):
        self.reference["medidas"][-1] = dict(self.reference["medidas"][0])
        self.assert_failure("medida duplicada")

    def test_incomplete_reference_sample_fails(self):
        self.reference["medidas"][0]["areas"].pop()
        self.assert_failure("areas incompletas")

    def test_unstable_reference_fails(self):
        values = [1] * 143 + [100]
        mean, deviation, se = comparator.stats(values)
        self.reference["medidas"][0].update(
            areas=values, media=mean, desvio_padrao=deviation, se_rel=se)
        self.assert_failure("SE Godot > 5%")

    def test_invalid_reference_area_fails(self):
        self.reference["medidas"][0]["areas"][0] = 0
        self.assert_failure("mascara vazia ou area invalida")

    def test_inconsistent_reference_summaries_fail(self):
        for key in ("media", "desvio_padrao", "se_rel"):
            with self.subTest(key=key):
                self.reference = valid_reference()
                self.reference["medidas"][0][key] = 1.0
                self.assert_failure(f"{key} inconsistente")

    def test_nonfinite_reference_summary_fails(self):
        for value in (float("nan"), float("inf")):
            with self.subTest(value=value):
                self.reference["medidas"][0]["media"] = value
                self.assert_failure("media inconsistente")

    def test_inconsistent_empty_mask_count_fails(self):
        self.reference["medidas"][0]["mascaras_vazias"] = 1
        self.assert_failure("mascaras_vazias inconsistente")


if __name__ == "__main__":
    unittest.main()
