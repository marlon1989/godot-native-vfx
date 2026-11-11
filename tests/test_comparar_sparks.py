"""Testes do contrato S3: a referencia e o CSV de VFX_Sparks nao podem gerar falso PASS."""
import contextlib
import csv
import io
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools" / "godot_ref"))
import comparar_sparks as comparator
import medir_sparks as measure

NAMES = ("VFX_Sparks01", "VFX_Sparks02")
FRAMES = {"VFX_Sparks01": (36, 38, 40), "VFX_Sparks02": (16, 32, 38)}
SEEDS = tuple(100000 * k + 7 for k in range(1, 145))


class ComparatorTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.ref_path = Path(tmp.name) / "reference.json"
        self.csv_path = Path(tmp.name) / "runtime.csv"
        measures = [{"prefab": name, "quadro": frame, "areas": [100] * 144,
                     "media": 100.0, "se_rel": 0.0}
                    for name in NAMES for frame in FRAMES[name]]
        self.reference = {"godot": "4.7.2-stable", "revisao": 1, "fps": 60,
                          "resolucao": [640, 360], "limiar": 60,
                          "tolerancia": 0.15, "se_max": 0.05,
                          "seeds": list(SEEDS), "medidas": measures}
        self.rows = [[name, seed, 100, 100, 100] for name in NAMES for seed in SEEDS]

    def run_comparator(self):
        self.ref_path.write_text(json.dumps(self.reference), encoding="utf-8")
        with self.csv_path.open("w", newline="", encoding="utf-8") as stream:
            csv.writer(stream).writerows(self.rows)
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            code = comparator.main(self.ref_path, self.csv_path)
        return code, output.getvalue()

    def test_identical_areas_pass(self):
        code, output = self.run_comparator()
        self.assertEqual(code, 0)
        self.assertEqual(output.count("PASS"), 6)

    def test_committed_reference_is_valid(self):
        path = Path(__file__).resolve().parents[1] / "tests/fixtures/godot_ref/sparks.json"
        self.assertEqual(len(comparator.read_reference(path)), 6)

    def test_large_area_difference_fails(self):
        for row in self.rows:
            if row[0] == NAMES[0]:
                row[2] = 200
        code, output = self.run_comparator()
        self.assertEqual(code, 1)
        self.assertIn(f"FAIL {NAMES[0]} q36", output)
        self.assertEqual(output.count("PASS"), 5)

    def test_ratio_boundaries(self):
        for value, should_pass in ((84, False), (85, True), (115, True), (116, False)):
            with self.subTest(value=value):
                for row in self.rows:
                    if row[0] == NAMES[0]:
                        row[2] = value
                code, output = self.run_comparator()
                self.assertEqual(code, 0 if should_pass else 1, output)

    def test_later_frames_use_own_columns(self):
        for row in self.rows:
            if row[0] == NAMES[1]:
                row[3], row[4] = 180, 220
        code, output = self.run_comparator()
        self.assertEqual(code, 1, output)
        self.assertIn(f"PASS {NAMES[1]} q16", output)
        self.assertIn(f"FAIL {NAMES[1]} q32", output)
        self.assertIn(f"FAIL {NAMES[1]} q38", output)
        self.assertIn(f"PASS {NAMES[0]} q38", output)

    def test_missing_seed_fails(self):
        self.rows.pop()
        code, output = self.run_comparator()
        self.assertEqual(code, 1)
        self.assertIn("amostra runtime incompleta", output)

    def test_duplicate_seed_fails(self):
        self.rows.append(list(self.rows[0]))
        code, output = self.run_comparator()
        self.assertEqual(code, 1)
        self.assertIn("seed duplicada", output)

    def test_boolean_metadata_fails(self):
        self.reference["revisao"] = True
        code, output = self.run_comparator()
        self.assertEqual(code, 1)
        self.assertIn("metadado invalido: revisao", output)

    def test_float_seeds_fail(self):
        self.reference["seeds"][0] = float(self.reference["seeds"][0])
        code, output = self.run_comparator()
        self.assertEqual(code, 1)
        self.assertIn("elemento invalido em seeds", output)

    def test_float_frame_fails(self):
        self.reference["medidas"][0]["quadro"] = 36.0
        code, output = self.run_comparator()
        self.assertEqual(code, 1)
        self.assertIn("tipo de chave invalido", output)

    def test_infinite_summary_fails(self):
        self.reference["medidas"][0]["media"] = float("inf")
        code, output = self.run_comparator()
        self.assertEqual(code, 1, output)

    def test_unstable_reference_fails(self):
        self.reference["medidas"][0]["areas"] = [0] * 143 + [100]
        code, output = self.run_comparator()
        self.assertEqual(code, 1)
        self.assertIn("SE Godot > 5%", output)

    def test_exact_se_boundary(self):
        for last, should_pass in ((489, True), (490, False)):
            with self.subTest(last=last):
                values = [57] * 143 + [last]
                row = self.reference["medidas"][0]
                row["areas"] = values
                row["media"], row["se_rel"] = comparator.stats(values)
                for runtime_row in self.rows:
                    if runtime_row[0] == NAMES[0]:
                        runtime_row[2] = 60
                self.assertEqual(self.run_comparator()[0], 0 if should_pass else 1)
                self.assertEqual(measure.se_within_limit(values), should_pass)

    def test_frames_of_other_layer_fail(self):
        self.reference["medidas"][0]["quadro"] = 16
        code, output = self.run_comparator()
        self.assertEqual(code, 1)
        self.assertIn("medida inesperada", output)

    def test_nonfinite_summary_fails(self):
        self.reference["medidas"][0]["media"] = float("nan")
        code, output = self.run_comparator()
        self.assertEqual(code, 1, output)

    def test_changed_metadata_fails(self):
        self.reference["limiar"] = 40
        code, output = self.run_comparator()
        self.assertEqual(code, 1)
        self.assertIn("metadado invalido: limiar", output)

    def test_changed_se_summary_fails(self):
        self.reference["medidas"][0]["se_rel"] = 0.1
        code, output = self.run_comparator()
        self.assertEqual(code, 1)
        self.assertIn("SE da fixture inconsistente", output)

    def test_impossible_reference_area_fails(self):
        self.reference["medidas"][0]["areas"] = [230401] * 144
        self.reference["medidas"][0]["media"] = 230401.0
        code, output = self.run_comparator()
        self.assertEqual(code, 1)
        self.assertIn("area invalida", output)

    def test_impossible_runtime_area_fails(self):
        for row in self.rows:
            if row[0] == NAMES[0]:
                row[2] = 230401
        code, output = self.run_comparator()
        self.assertEqual(code, 1)
        self.assertIn("area invalida", output)

    def test_nonobject_reference_fails_cleanly(self):
        self.reference = []
        code, output = self.run_comparator()
        self.assertEqual(code, 1)
        self.assertIn("FAIL", output)


if __name__ == "__main__":
    unittest.main()
