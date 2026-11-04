"""E3: nenhum arquivo nosso rastreado tem espaço sobrando nem marcador de conflito (git diff --check)."""
import subprocess
import unittest
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
# Código vendorizado não é reformatado por nós.
EXCLUIDOS = [":(exclude)third_party/", ":(exclude)sprites/demo/"]


def git(*args):
    return subprocess.run(["git", *args], cwd=RAIZ, input="", capture_output=True,
                          text=True, encoding="utf-8")


class GitCheckTest(unittest.TestCase):
    def test_arvore_sem_espaco_nem_conflito(self):
        vazia = git("hash-object", "-t", "tree", "--stdin").stdout.strip()
        self.assertRegex(vazia, r"^[0-9a-f]{40}$")
        r = git("diff", "--check", vazia, "--", ".", *EXCLUIDOS)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)


if __name__ == "__main__":
    unittest.main()
