"""Exercita o oráculo de identidade e conteúdo usado pelo piloto de impacto."""
import tempfile
import unittest
from pathlib import Path
from zipfile import ZipFile

from tools.piloto_impacto_godot import extrair_variante

DESTINO = "vfx/piloto/piloto_b"
TEXTURA = "Textures/Texture04.png"


class PilotoImpactoZipTest(unittest.TestCase):
    def setUp(self):
        temporario = tempfile.TemporaryDirectory()
        self.addCleanup(temporario.cleanup)
        self.pasta = Path(temporario.name)

    def pacote(self, raiz="piloto_b", recurso=TEXTURA, extra=None, *, azul=2):
        arquivo = self.pasta / "piloto_b.zip"
        with ZipFile(arquivo, "w") as zip_aberto:
            zip_aberto.writestr("piloto_b.tscn", f'''[gd_scene format=3]
[ext_resource type="Texture2D" path="res://{DESTINO}/{recurso}" id="1"]
[sub_resource type="ParticleProcessMaterial" id="Material"]
color = Color(1, 0.72, {azul}, 0.9)
[sub_resource type="ParticleProcessMaterial" id="Outro"]
color = Color(1, 0.72, 2, 0.9)
[node name="{raiz}" type="Node3D"]
[node name="Clarão" type="GPUParticles3D" parent="."]
process_material = SubResource("Material")
''')
            zip_aberto.writestr(TEXTURA, b"textura")
            if extra:
                zip_aberto.writestr(extra, b"entrada indevida")
        return arquivo

    def test_extrai_cena_e_recurso_no_destino(self):
        projeto = self.pasta / "godot"
        cena = extrair_variante(self.pacote(), "piloto_b", DESTINO, projeto)
        self.assertEqual(cena, f"res://{DESTINO}/piloto_b.tscn")
        self.assertEqual((projeto / DESTINO / TEXTURA).read_bytes(), b"textura")

    def test_rejeita_cena_a_quando_zip_e_tscn_se_chamam_b(self):
        with self.assertRaisesRegex(ValueError, "nó raiz.*piloto_b"):
            extrair_variante(self.pacote(raiz="piloto_a"), "piloto_b", DESTINO, self.pasta / "godot")
        self.assertFalse((self.pasta / "godot").exists())

    def test_rejeita_cor_original_quando_os_nomes_identificam_b(self):
        with self.assertRaisesRegex(ValueError, "azul 2 salvo em piloto_b"):
            extrair_variante(self.pacote(azul=0.28), "piloto_b", DESTINO, self.pasta / "godot")
        self.assertFalse((self.pasta / "godot").exists())

    def test_rejeita_recurso_ausente_e_entrada_fora_do_destino(self):
        projeto = self.pasta / "godot"
        with self.assertRaisesRegex(ValueError, "recursos da cena"):
            extrair_variante(self.pacote(recurso="ausente.png"), "piloto_b", DESTINO, projeto)
        with self.assertRaisesRegex(ValueError, "Entrada inválida"):
            extrair_variante(self.pacote(extra="../fora.txt"), "piloto_b", DESTINO, projeto)
        self.assertFalse(projeto.exists())


if __name__ == "__main__":
    unittest.main()
