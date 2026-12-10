"""Verifica quando o hook Stop pode aceitar a evidência do portão."""
import subprocess
import tempfile
import unittest
from pathlib import Path

from tools.verify_stop import RECIBO, iniciar, registrar, resposta_stop


class VerifyStopTest(unittest.TestCase):
    def setUp(self):
        temporario = tempfile.TemporaryDirectory()
        self.addCleanup(temporario.cleanup)
        self.raiz = Path(temporario.name)
        self.git("init", "-q")
        (self.raiz / ".gitignore").write_text("build/\n", encoding="ascii")
        self.codigo = self.raiz / "codigo.js"
        self.codigo.write_text("base\n", encoding="ascii")
        self.git("add", ".gitignore", "codigo.js")

    def git(self, *args):
        subprocess.run(["git", *args], cwd=self.raiz, check=True, capture_output=True)

    def test_aceita_recibo_do_checkout_e_verifica_arquivos_novos(self):
        registrar(self.raiz, iniciar(self.raiz))
        self.assertEqual(resposta_stop(self.raiz, {}), {})
        (self.raiz / "teste novo.js").write_text("mudança\n", encoding="utf-8")
        self.assertEqual(resposta_stop(self.raiz, {})["decision"], "block")

    def test_alteracao_durante_portao_impede_registro(self):
        esperada = iniciar(self.raiz)
        self.codigo.unlink()
        with self.assertRaisesRegex(ValueError, "checkout mudou"):
            registrar(self.raiz, esperada)
        self.assertFalse((self.raiz / RECIBO).exists())

    def test_stage_invalida_recibo_mesmo_com_os_mesmos_arquivos(self):
        (self.raiz / "novo.js").write_text("a  \n", encoding="ascii")
        registrar(self.raiz, iniciar(self.raiz))
        self.git("add", "novo.js")
        self.assertEqual(resposta_stop(self.raiz, {})["decision"], "block")

    def test_reinicio_do_portao_invalida_recibo_e_evita_loop(self):
        registrar(self.raiz, iniciar(self.raiz))
        iniciar(self.raiz)
        self.assertEqual(resposta_stop(self.raiz, {})["decision"], "block")
        self.assertIn("systemMessage", resposta_stop(self.raiz, {"stop_hook_active": True}))


if __name__ == "__main__":
    unittest.main()
