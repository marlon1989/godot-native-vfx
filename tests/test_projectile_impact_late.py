"""Contrato do oraculo tardio dos dois impactos Projectile."""
import json
import os
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools" / "godot_ref"))
import medir_projectile_impact_late as oracle


def valid_rows():
    return [{"prefab": prefab, "quadro": frame, "areas": [100] * 144,
             "media": 100.0, "desvio_padrao": 0.0, "se_rel": 0.0,
             "mascaras_vazias": 0}
            for prefab in oracle.PREFABS for frame in oracle.FRAMES]


def valid_reference():
    return {"godot": "4.7.2-stable", "revisao": 1, "fps": 60,
            "resolucao": [640, 360], "fundo": [24, 24, 32],
            "limiar_delta": 60, "limiar_ponderado": 84912,
            "se_max": 0.05, "selecao": "ALL",
            "seeds": list(oracle.SEEDS), "medidas": valid_rows()}


class LateImpactOracleTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.tmp = Path(tmp.name)

    def test_contract_is_exact(self):
        self.assertEqual(oracle.PREFABS, ("vfx_Projectile01_Impact",
                                         "vfx_Projectile02_Impact"))
        self.assertEqual(oracle.FRAMES, (20, 25, 30))
        self.assertEqual((len(oracle.SEEDS), oracle.SEEDS[0], oracle.SEEDS[-1]),
                         (144, 100007, 14400007))
        self.assertEqual(oracle.CONTROL_SEEDS, (100007, 7200007, 14400007))

    def test_nodes_are_exact(self):
        self.assertEqual(len(oracle.NODES[oracle.PREFABS[0]]), 8)
        self.assertEqual(len(oracle.NODES[oracle.PREFABS[1]]), 9)
        self.assertIn("Fire", oracle.NODES[oracle.PREFABS[0]])
        self.assertIn("ImpactBeam", oracle.NODES[oracle.PREFABS[1]])

    def test_luma_threshold_includes_exact_boundary(self):
        path = self.tmp / "boundary.png"
        image = Image.new("RGB", (640, 360), (24, 24, 32))
        image.putpixel((0, 0), (2, 118, 132))
        image.save(path)
        self.assertEqual(oracle.area(path), 1)

    def test_wrong_resolution_fails(self):
        path = self.tmp / "small.png"
        Image.new("RGB", (2, 2), (255, 255, 255)).save(path)
        with self.assertRaisesRegex(ValueError, "resolucao invalida"):
            oracle.area(path)

    def test_reference_rejects_missing_seed(self):
        reference = valid_reference()
        reference["seeds"].pop()
        with self.assertRaisesRegex(ValueError, "metadado invalido: seeds"):
            oracle.validate_reference(reference)

    def test_reference_rejects_empty_mask(self):
        reference = valid_reference()
        reference["medidas"][0]["areas"][0] = 0
        with self.assertRaisesRegex(ValueError, "mascara vazia"):
            oracle.validate_reference(reference)

    def test_reference_rejects_incomplete_areas(self):
        reference = valid_reference()
        reference["medidas"][0]["areas"].pop()
        with self.assertRaisesRegex(ValueError, "areas incompletas"):
            oracle.validate_reference(reference)

    def test_reference_rejects_unstable_sample(self):
        reference = valid_reference()
        reference["medidas"][0]["areas"] = [1] * 143 + [100]
        with self.assertRaisesRegex(ValueError, "SE Godot > 5%"):
            oracle.validate_reference(reference)

    def test_reference_rejects_inconsistent_summary(self):
        reference = valid_reference()
        reference["medidas"][0]["desvio_padrao"] = 1.0
        with self.assertRaisesRegex(ValueError, "desvio_padrao inconsistente"):
            oracle.validate_reference(reference)

    def test_write_requires_update_guard(self):
        output = self.tmp / "reference.json"
        with mock.patch.dict(os.environ, {}, clear=True):
            with self.assertRaisesRegex(SystemExit, "VFX_UPDATE_BASELINE=1"):
                oracle.write_reference(valid_rows(), output)
        self.assertFalse(output.exists())

    def test_committed_reference_is_valid(self):
        path = Path(__file__).resolve().parents[1] / "tests/fixtures/godot_ref/projectile_impact_late.json"
        reference = json.loads(path.read_text(encoding="utf-8"))
        self.assertEqual(len(oracle.validate_reference(reference)), 6)


if __name__ == "__main__":
    unittest.main()
