"""Verifica a higiene dos arquivos versionados e o orçamento do bastão."""
import os
import subprocess
import unittest
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
EXCLUIDOS = [":(exclude)third_party/", ":(exclude)sprites/demo/"]
SEM_AUTOCRLF = {**os.environ, "GIT_CONFIG_COUNT": "1",
                "GIT_CONFIG_KEY_0": "core.autocrlf", "GIT_CONFIG_VALUE_0": "false"}

def git(*args, env=None):
    return subprocess.run(["git", *args], cwd=RAIZ, input="", capture_output=True,
                          text=True, encoding="utf-8", env=env)

class GitCheckTest(unittest.TestCase):
    def checar(self, env=None):
        vazia = git("hash-object", "-t", "tree", "--stdin").stdout.strip()
        self.assertRegex(vazia, r"^[0-9a-f]{40}$")
        return git("-c", "core.whitespace=cr-at-eol", "diff", "--check", vazia, "--", ".", *EXCLUIDOS, env=env)

    def test_arvore_sem_espaco_nem_conflito(self):
        r = self.checar()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_crlf_nao_conta_como_espaco_sem_autocrlf(self):
        r = self.checar(SEM_AUTOCRLF)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_teto_de_caracteres_do_bastao(self):
        tarefa = len((RAIZ / "task.md").read_text(encoding="utf-8"))
        memoria = len((RAIZ / "PROJECT_MEMORY.md").read_text(encoding="utf-8"))
        self.assertLessEqual(tarefa, 5000, "task.md excedeu o orçamento do bastão")
        self.assertLessEqual(tarefa + memoria, 8000, "O bastão excedeu o orçamento total")

if __name__ == "__main__":
    unittest.main()
