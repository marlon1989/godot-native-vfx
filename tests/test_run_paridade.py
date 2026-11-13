"""Contrato de tests/run_paridade.py: falha do medidor ou do comparador nunca vira exit 0."""
import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
RUNNER = RAIZ / "tests" / "run_paridade.py"
RUNTIME = """import sys
sys.stderr.write("AVISO_STDERR\\n")
print("VFX_A," + sys.argv[1] + "," + sys.argv[2])
print("VFX_B,7,8")
sys.exit(CODE)
"""
COMPARADOR = """import json, os, sys
from pathlib import Path
visto = dict(ref=sys.argv[1], csv_path=sys.argv[2], cwd=os.getcwd(),
             csv=Path(sys.argv[2]).read_bytes().decode("utf-8"))
Path(__file__).with_name("registro.json").write_text(json.dumps(visto), encoding="utf-8")
print("COMPARADOR RODOU")
sys.exit(CODE)
"""


class RunParidadeTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.pasta = Path(tmp.name)
        self.registro = self.pasta / "registro.json"

    def script(self, nome, modelo, code):
        caminho = self.pasta / nome
        caminho.write_text(modelo.replace("CODE", str(code)), encoding="utf-8")
        return caminho

    def executavel(self, code):
        """Embrulho executável do medidor falso: .cmd no Windows, sh com exec nos demais."""
        alvo = self.script("runtime.py", RUNTIME, code)
        if os.name == "nt":
            exe = self.pasta / "runtime.cmd"
            exe.write_text(f'@"{sys.executable}" "{alvo}" %*\n', encoding="utf-8")
            return exe
        exe = self.pasta / "runtime.sh"
        exe.write_text(f'#!/bin/sh\nexec "{sys.executable}" "{alvo}" "$@"\n', encoding="utf-8")
        exe.chmod(0o755)
        return exe

    def rodar(self, code_runtime, code_comparador):
        comparador = self.script("comparar.py", COMPARADOR, code_comparador)
        args = [str(self.executavel(code_runtime)), "1", "144", str(comparador), "ref.json"]
        return subprocess.run([sys.executable, str(RUNNER), *args], cwd=self.pasta,
                              capture_output=True, text=True, encoding="utf-8")

    def test_runtime_que_falha_nao_e_mascarado(self):
        r = self.rodar(3, 0)
        self.assertEqual(r.returncode, 3, r.stdout + r.stderr)
        self.assertIn("FAIL", r.stdout)
        self.assertFalse(self.registro.exists(), "o comparador rodou com o medidor quebrado")

    def test_comparador_que_falha_derruba_o_runner(self):
        r = self.rodar(0, 5)
        self.assertEqual(r.returncode, 5, r.stdout + r.stderr)
        self.assertIn("COMPARADOR RODOU", r.stdout)

    def test_sucesso_entrega_o_csv_ao_comparador(self):
        r = self.rodar(0, 0)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("COMPARADOR RODOU", r.stdout)
        visto = json.loads(self.registro.read_text(encoding="utf-8"))
        self.assertEqual(visto["csv"], "VFX_A,1,144\nVFX_B,7,8\n")
        self.assertEqual(visto["ref"], "ref.json")
        self.assertTrue(os.path.samefile(visto["cwd"], RAIZ))
        self.assertFalse(Path(visto["csv_path"]).exists(), "o CSV temporário ficou no disco")

    def test_uso_invalido_sai_com_dois(self):
        r = subprocess.run([sys.executable, str(RUNNER), "so_um_arg"], cwd=self.pasta,
                           capture_output=True, text=True, encoding="utf-8")
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
        self.assertIn("uso:", r.stdout)


if __name__ == "__main__":
    unittest.main()
