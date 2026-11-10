"""Testes do contrato S4: a referencia e o CSV nao podem gerar falso PASS."""
import contextlib
import csv
import io
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools" / "godot_ref"))
import comparar_projectile as comparator
import medir_projectile as measure

NAMES = ("vfx_Projectile01_Impact", "vfx_Projectile01_Muzzle",
         "vfx_Projectile02_Impact", "vfx_Projectile02_Muzzle")
SEEDS = [100000 * k + 7 for k in range(1, 97)]


class ComparatorTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.ref_path = Path(tmp.name) / "reference.json"
        self.csv_path = Path(tmp.name) / "runtime.csv"
        measures = [{"prefab": name, "quadro": frame, "areas": [100] * 96,
                     "media": 100.0, "se_rel": 0.0}
                    for name in NAMES for frame in (3, 8, 15)]
        self.reference = {"godot": "4.7.2-stable", "revisao": 1, "fps": 60,
                          "resolucao": [640, 360], "limiar": 60,
                          "tolerancia": 0.15, "se_max": 0.05,
                          "seeds": SEEDS, "medidas": measures}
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
        self.assertEqual(output.count("PASS"), 12)

    def test_committed_reference_is_valid(self):
        path = Path(__file__).resolve().parents[1] / "tests/fixtures/godot_ref/projectile.json"
        self.assertEqual(len(comparator.read_reference(path)), 12)

    def test_large_area_difference_fails(self):
        for row in self.rows:
            if row[0] == NAMES[0]:
                row[2] = 200
        code, output = self.run_comparator()
        self.assertEqual(code, 1)
        self.assertIn(f"FAIL {NAMES[0]} q3", output)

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
            if row[0] == NAMES[0]:
                row[3], row[4] = 200, 200
        code, output = self.run_comparator()
        self.assertEqual(code, 1, output)
        self.assertIn(f"PASS {NAMES[0]} q3", output)
        self.assertIn(f"FAIL {NAMES[0]} q8", output)
        self.assertIn(f"FAIL {NAMES[0]} q15", output)

    def test_missing_or_duplicate_seed_fails(self):
        self.rows.pop()
        self.assertEqual(self.run_comparator()[0], 1)
        self.rows.append(self.rows[0])
        self.assertEqual(self.run_comparator()[0], 1)

    def test_unstable_reference_fails(self):
        self.reference["medidas"][0]["areas"] = [0] * 95 + [100]
        code, output = self.run_comparator()
        self.assertEqual(code, 1)
        self.assertIn("SE Godot > 5%", output)

    def test_exact_se_boundary(self):
        for last, should_pass in ((345, True), (346, False)):
            with self.subTest(last=last):
                values = [57] * 95 + [last]
                row = self.reference["medidas"][0]
                row["areas"] = values
                row["media"], row["se_rel"] = comparator.stats(values)
                for runtime_row in self.rows:
                    if runtime_row[0] == NAMES[0]:
                        runtime_row[2] = 60
                self.assertEqual(self.run_comparator()[0], 0 if should_pass else 1)
                self.assertEqual(measure.se_within_limit(values), should_pass)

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
        self.reference["medidas"][0]["areas"] = [230401] * 96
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
