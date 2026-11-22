"""Testes de contrato de comparar_fogos.py: sem falso PASS em area, centroide ou RGB."""
import contextlib
import csv
import io
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools" / "godot_ref"))
import comparar_fogos as comparator

FRAMES = (12, 28, 42, 58)
SEEDS = tuple(100000 * k + 7 for k in range(1, 25))


class FogosComparatorTest(unittest.TestCase):
    """Valida limites positivos e negativos do comparador de fogos 3D."""

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.ref_path = Path(tmp.name) / "ref.json"
        self.csv_path = Path(tmp.name) / "rt.csv"
        medidas = [{
            "quadro": q, "areas": [1000] * 24, "media": 1000.0, "se_rel": 0.0,
            "centroide": [320.0, 180.0], "rgb": [180.0, 140.0, 80.0],
        } for q in FRAMES]
        self.ref = {
            "godot": "4.7.2-stable", "revisao": 1, "efeito": "fogos_artificio_3d",
            "fps": 60, "resolucao": [640, 360], "limiar": 60,
            "tolerancia_area": 0.15, "tolerancia_centroide": 6.0, "tolerancia_rgb": 12.0,
            "se_max": 0.05, "seeds": list(SEEDS), "medidas": medidas,
        }
        self.rows = [["fogos_artificio_3d", s, q, 1000, 320.0, 180.0, 180.0, 140.0, 80.0]
                     for s in SEEDS for q in FRAMES]

    def run_cmp(self):
        """Grava fixture + CSV temporarios e executa o comparador."""
        self.ref_path.write_text(json.dumps(self.ref), encoding="utf-8")
        with self.csv_path.open("w", newline="", encoding="utf-8") as f:
            csv.writer(f).writerows(self.rows)
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            code = comparator.main(self.ref_path, self.csv_path)
        return code, buf.getvalue()

    def test_committed_reference_is_valid(self):
        """A fixture commitada de fogos_artificio_3d passa na validacao estrita."""
        path = Path(__file__).resolve().parents[1] / "tests/fixtures/godot_ref/fogos_artificio_3d.json"
        self.assertEqual(len(comparator.read_reference(path)), 4)

    def test_identical_passes(self):
        """Medicoes identicas passam nos 4 quadros."""
        code, out = self.run_cmp()
        self.assertEqual(code, 0, out)
        self.assertEqual(out.count("PASS"), 4)

    def test_area_out_of_range_fails(self):
        """Desvio de area acima de 15% reprova o quadro."""
        for r in self.rows:
            if r[2] == 28:
                r[3] = 1200
        code, out = self.run_cmp()
        self.assertEqual(code, 1)
        self.assertIn("FAIL fogos_artificio_3d q28", out)

    def test_centroid_shift_fails(self):
        """Deslocamento de centroide acima de 6 px reprova o quadro."""
        for r in self.rows:
            if r[2] == 42:
                r[4] = 327.0
        code, out = self.run_cmp()
        self.assertEqual(code, 1)
        self.assertIn("FAIL fogos_artificio_3d q42", out)

    def test_rgb_shift_fails(self):
        """Desvio de cor acima de 12 niveis por canal reprova o quadro."""
        for r in self.rows:
            if r[2] == 58:
                r[6] = 195.0
        code, out = self.run_cmp()
        self.assertEqual(code, 1)
        self.assertIn("FAIL fogos_artificio_3d q58", out)

    def test_missing_seed_fails(self):
        """Amostra incompleta falha explicitamente."""
        self.rows.pop()
        code, out = self.run_cmp()
        self.assertEqual(code, 1)
        self.assertIn("amostra runtime incompleta", out)


if __name__ == "__main__":
    unittest.main()
