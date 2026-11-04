"""T3: tools/check_rules.py mede func-len, params e file-len e só aceita exceções com motivo."""
import io
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import check_rules as cr  # noqa: E402


def c_func(nome, corpo_linhas, params="void"):
    """Função C com assinatura + '{' + corpo + '}' = corpo_linhas + 3 linhas."""
    return f"static int {nome}({params})\n{{\n" + "    x++;\n" * corpo_linhas + "}\n"


def regras(rel, texto):
    return [(v[1], v[2], v[3]) for v in cr.violacoes(rel, texto)]


class LimitesTest(unittest.TestCase):
    def test_c_30_linhas_passa_31_falha(self):
        self.assertEqual(regras("src/a.c", c_func("ok", 27)), [])
        self.assertEqual(regras("src/a.c", c_func("longa", 28)), [("longa", "func-len", 31)])

    def test_c_params_4_passa_5_falha_void_zero(self):
        self.assertEqual(regras("src/a.c", c_func("q", 1, "int a, int b, int c, int d")), [])
        self.assertEqual(regras("src/a.c", c_func("c", 1, "int a, int b, int c, int d, int (*f)(int, int)")),
                         [("c", "params", 5)])

    def test_c_chaves_em_strings_e_comentarios_nao_contam(self):
        texto = c_func("s", 1).replace("x++;", 'p("{{{"); /* { */ // }')
        self.assertEqual(regras("src/a.c", texto), [])
        self.assertEqual(len(cr.funcoes_chaves(texto, False)), 1)

    def test_c_if_e_struct_nao_sao_funcoes(self):
        texto = "struct S {\n int a;\n};\nstatic const int T[2] = {1, 2};\n" + c_func("f", 1).replace(
            "x++;", "if (x) { y(); }")
        self.assertEqual([f[0] for f in cr.funcoes_chaves(texto, False)], ["f"])

    def test_js_function_arrow_e_metodo(self):
        corpo = "  x++;\n" * 29
        texto = (f"function a(p) {{\n{corpo}}}\nconst b = (p, q) => {{\n{corpo}}};\n"
                 f"const o = {{ m(a, b, c, d, e) {{ return 1; }} }};\n")
        self.assertEqual(regras("web/x.js", texto),
                         [("a", "func-len", 31), ("b", "func-len", 31), ("m", "params", 5)])

    def test_js_iife_do_modulo_nao_conta_mas_funcoes_internas_sim(self):
        interna = "  function f() {\n" + "    x++;\n" * 30 + "  }\n"
        texto = "var M = (function () {\n" + interna + "  return {};\n})();\n"
        self.assertEqual(regras("web/x.js", texto), [("f", "func-len", 32)])

    def test_js_template_com_chave(self):
        texto = "const g = (a) => {\n  return `{${a}`;\n};\n"
        self.assertEqual([f[0] for f in cr.funcoes_chaves(texto, True)], ["g"])

    def test_py_def_conta_decorador_e_ignora_self(self):
        texto = "class C:\n    @staticmethod\n    def f(a, b, c, d, e):\n" + "        pass\n" * 29
        self.assertEqual(regras("server/x.py", texto), [("f", "func-len", 31), ("f", "params", 5)])
        self.assertEqual(regras("server/x.py", "class C:\n    def g(self, a, b, c, d):\n        pass\n"), [])

    def test_arquivo_500_passa_501_falha(self):
        self.assertEqual(regras("src/a.h", "int x;\n" * 500), [])
        self.assertEqual(regras("src/a.h", "int x;\n" * 501), [(None, "file-len", 501)])


class WaiversTest(unittest.TestCase):
    def rodar(self, waivers):
        """main() sobre um src/a.c com uma função de 5 parâmetros, numa raiz temporária."""
        with tempfile.TemporaryDirectory() as d:
            raiz = Path(d)
            (raiz / "src").mkdir()
            (raiz / "src" / "a.c").write_text(c_func("f", 1, "int a, int b, int c, int d, int e"), encoding="utf-8")
            if waivers is not None:
                (raiz / cr.WAIVERS).write_text(waivers, encoding="utf-8")
            antiga, cr.RAIZ = cr.RAIZ, raiz
            saida = io.StringIO()
            try:
                with redirect_stdout(saida):
                    codigo = cr.main(["--explain"])
            finally:
                cr.RAIZ = antiga
            return codigo, saida.getvalue()

    def test_sem_waiver_falha_e_explica(self):
        codigo, saida = self.rodar(None)
        self.assertEqual(codigo, 1)
        self.assertIn("src/a.c:1: f() params 5 > 4", saida)
        self.assertIn("Agrupe", saida)

    def test_waiver_com_motivo_aceita(self):
        codigo, saida = self.rodar("src/a.c:f params  # API pública fixa\n")
        self.assertEqual(codigo, 0, saida)
        self.assertIn("0 violações, 1 exceções usadas", saida)

    def test_waiver_sem_motivo_e_waiver_sobrando_falham(self):
        codigo, saida = self.rodar("src/a.c:f params\n")
        self.assertEqual(codigo, 1)
        self.assertIn("inválido", saida)
        codigo, saida = self.rodar("src/a.c:f params  # ok\nsrc/a.c:g func-len  # velho\n")
        self.assertEqual(codigo, 1)
        self.assertIn("exceção sem violação", saida)


if __name__ == "__main__":
    unittest.main()
