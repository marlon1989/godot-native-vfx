"""E3: nenhum arquivo nosso rastreado tem espaço sobrando nem marcador de conflito (git diff --check)."""
import os
import subprocess
import unittest
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
# Código vendorizado não é reformatado por nós.
EXCLUIDOS = [":(exclude)third_party/", ":(exclude)sprites/demo/"]
# Sem autocrlf, o CRLF do Windows conta como espaço sobrando; o teste novo prova que não conta.
SEM_AUTOCRLF = {**os.environ, "GIT_CONFIG_COUNT": "1",
                "GIT_CONFIG_KEY_0": "core.autocrlf", "GIT_CONFIG_VALUE_0": "false"}


def git(*args, env=None):
    return subprocess.run(["git", *args], cwd=RAIZ, input="", capture_output=True,
                          text=True, encoding="utf-8", env=env)


class GitCheckTest(unittest.TestCase):
    def checar(self, env=None):
        vazia = git("hash-object", "-t", "tree", "--stdin").stdout.strip()
        self.assertRegex(vazia, r"^[0-9a-f]{40}$")
        # cr-at-eol: o CR do fim de linha não é espaço sobrando; espaço antes do CR continua sendo.
        return git("-c", "core.whitespace=cr-at-eol", "diff", "--check", vazia, "--", ".", *EXCLUIDOS, env=env)

    def test_arvore_sem_espaco_nem_conflito(self):
        r = self.checar()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_crlf_nao_conta_como_espaco_sem_autocrlf(self):
        r = self.checar(SEM_AUTOCRLF)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)


if __name__ == "__main__":
    unittest.main()
