"""T3: tools/check_rules.py mede func-len, params e file-len e só aceita exceções com motivo."""
import io
import json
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

    def test_runtime_nao_usa_rng_global_ou_relogio(self):
        for chamada in ("rand", "GetRandomValue", "SetRandomSeed", "GetTime", "GetFrameTime", "time", "clock"):
            with self.subTest(chamada=chamada):
                codigo = f"#define FONTE {chamada}\n"
                self.assertEqual(regras("src/vfx.c", codigo), [(None, "runtime-nondeterminism", 1)])
                self.assertEqual(regras("src/main.c", codigo), [])

    def test_runtime_ignora_identificadores_em_strings_e_comentarios(self):
        codigo = 'const char *nome = "GetTime"; /* rand */\nint tempo = 0;\n'
        self.assertEqual(regras("src/vfx.h", codigo), [])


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


class ComentariosTest(unittest.TestCase):
    def rodar_arvore(self, arquivos, baseline=None, argv=()):
        """Executa cr.main() sobre uma árvore temporária com baseline opcional."""
        with tempfile.TemporaryDirectory() as d:
            raiz = Path(d)
            for rel, texto in arquivos.items():
                p = raiz / rel
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_text(texto, encoding="utf-8")
            bl_arq = raiz / cr.COMMENT_BASELINE
            if baseline is not None:
                bl_arq.write_text(json.dumps(baseline, indent=2) + "\n", encoding="utf-8")
            antiga, cr.RAIZ = cr.RAIZ, raiz
            saida = io.StringIO()
            try:
                with redirect_stdout(saida):
                    codigo = cr.main(list(argv))
            finally:
                cr.RAIZ = antiga
            pos_bl = bl_arq.read_text(encoding="utf-8") if bl_arq.exists() else None
            return codigo, saida.getvalue(), pos_bl

    def test_detecta_comentarios_e_ignora_strings(self):
        self.assertEqual(cr.contar_comentarios("src/a.c", 'const char *s = "// /*"; /* a */\nint x = 1; // b\n'), (2, 1))
        self.assertEqual(cr.contar_comentarios("src/a.c", 'const char *s = "// /*";\n'), (0, 0))
        self.assertEqual(cr.contar_comentarios("src/a.h", "int f(void); /* h */\n"), (1, 1))
        js = 'const a = "//"; const b = \'/*\'; const c = `//`; // c1\n/* c2\n */\n'
        self.assertEqual(cr.contar_comentarios("web/a.js", js), (2, 1))
        self.assertEqual(cr.contar_comentarios("server/a.py", 's = "# texto"\n# real\n'), (1, 2))
        self.assertEqual(cr.contar_comentarios("shaders/a.fs", "// topo\nvoid main() {}\n"), (1, 1))
        self.assertEqual(cr.contar_comentarios("shaders/a.vs", "/* vs */\nvoid main() {}\n"), (1, 1))

    def test_js_regex_e_divisao(self):
        js_ok = "const ok = !/^(Muzzle|Impact)\\//.test(n) && /^\\/vfx\\//.test(u);\n"
        self.assertEqual(cr.contar_comentarios("web/a.js", js_ok), (0, 0))
        js_div = "const x = a / b /* c */ / d;\nconst r = /a\\/\\*b/gi;\n"
        self.assertEqual(cr.contar_comentarios("web/a.js", js_div), (1, 1))
        self.assertEqual(cr.contar_comentarios("web/a.js", "return /* c */ /a\\/b/;\n"), (1, 1))

    def test_allowlist_shaders_e_python(self):
        fs_ok = "uniform float u; // @range 0 5\nuniform vec3 c; // @color\nuniform float n; // @range -1.5 +2.5\n"
        self.assertEqual(cr.contar_comentarios("shaders/a.fs", fs_ok), (0, 0))
        self.assertEqual(cr.contar_comentarios("shaders/a.vs", "uniform float v; // @range 0 1\n"), (0, 0))
        self.assertEqual(cr.contar_comentarios("shaders/a.fs", "// nota\n"), (1, 1))
        self.assertEqual(cr.contar_comentarios("shaders/a.fs", "float x; // @range 0 5\n"), (1, 1))
        self.assertEqual(cr.contar_comentarios("shaders/a.fs", "// @color\n"), (1, 1))
        self.assertEqual(cr.contar_comentarios("shaders/a.fs", "uniform float u; // @range 0 5 extra\n"), (1, 1))
        self.assertEqual(cr.contar_comentarios("src/a.c", "uniform float u; // @range 0 5\n"), (1, 1))
        py_ok = '#!/usr/bin/env python3\n"""Docstring # com tralha."""\nimport sys  # noqa: E402\n'
        self.assertEqual(cr.contar_comentarios("server/a.py", py_ok), (0, 0))
        self.assertEqual(cr.contar_comentarios("server/a.py", "x = 1  # comentario\n"), (1, 1))
        self.assertEqual(cr.contar_comentarios("server/a.py", "\n#!/usr/bin/env python3\n"), (1, 2))

    def test_ratchet_check_folga_e_chave_morta(self):
        codigo, saida, _ = self.rodar_arvore({"src/a.c": "// novo\nint x;\n"}, argv=["--explain"])
        self.assertEqual(codigo, 1)
        self.assertIn("src/a.c:1: no-comments 1 > 0", saida)
        self.assertIn("no-comments", cr.EXPLICA)
        self.assertIn(cr.EXPLICA["no-comments"], saida)
        codigo, saida, _ = self.rodar_arvore({"src/a.c": "// 1\n// 2\n"}, baseline={"src/a.c": 2})
        self.assertEqual(codigo, 0, saida)
        codigo, saida, _ = self.rodar_arvore({"src/a.c": "// 1\n// 2\n"}, baseline={"src/a.c": 1})
        self.assertEqual(codigo, 1)
        self.assertIn("src/a.c:1: no-comments 2 > 1", saida)
        codigo, saida, _ = self.rodar_arvore({"src/a.c": "// 1\n"}, baseline={"src/a.c": 2})
        self.assertEqual(codigo, 1)
        self.assertIn("teto folgado", saida)
        codigo, saida, _ = self.rodar_arvore({"src/a.c": "int x;\n"}, baseline={"src/ausente.c": 1})
        self.assertEqual(codigo, 1)
        self.assertIn("src/ausente.c", saida)
        codigo, saida, _ = self.rodar_arvore({"src/a.c": "int x;\n"}, baseline={"src/a.c": 0})
        self.assertEqual(codigo, 1)

    def test_arquivo_unico_ignora_teto_folgado(self):
        with tempfile.TemporaryDirectory() as d:
            raiz = Path(d)
            (raiz / "src").mkdir()
            arq = raiz / "src" / "a.c"
            arq.write_text("// 1\n", encoding="utf-8")
            (raiz / cr.COMMENT_BASELINE).write_text('{"src/a.c": 2}\n', encoding="utf-8")
            antiga, cr.RAIZ = cr.RAIZ, raiz
            try:
                with redirect_stdout(io.StringIO()):
                    self.assertEqual(cr.main([str(arq)]), 0)
            finally:
                cr.RAIZ = antiga

    def test_init_e_update_comment_baseline(self):
        arqs = {"src/a.c": "// 1\n// 2\n", "src/limpo.c": "int ok;\n", "web/b.js": "// js\n"}
        codigo, _, bl = self.rodar_arvore(arqs, argv=["--init-comment-baseline"])
        self.assertEqual(codigo, 0)
        self.assertTrue(bl.endswith("\n"))
        self.assertEqual(json.loads(bl), {"src/a.c": 2, "web/b.js": 1})
        codigo, saida, bl = self.rodar_arvore(
            {"src/a.c": "// 1\n// 2\n// 3\n", "web/b.js": "// js\n"},
            baseline={"src/a.c": 2, "web/b.js": 1},
            argv=["--update-comment-baseline"],
        )
        self.assertEqual(codigo, 1, saida)
        self.assertEqual(json.loads(bl), {"src/a.c": 2, "web/b.js": 1})
        codigo, saida, bl = self.rodar_arvore(
            {"src/a.c": "// 1\n", "src/novo.c": "// n\n"},
            baseline={"src/a.c": 2},
            argv=["--update-comment-baseline"],
        )
        self.assertEqual(codigo, 1, saida)
        codigo, saida, bl = self.rodar_arvore(
            {"src/a.c": "// 1\n", "web/b.js": "var ok = 1;\n"},
            baseline={"src/a.c": 2, "web/b.js": 1, "src/removido.c": 1},
            argv=["--update-comment-baseline"],
        )
        self.assertEqual(codigo, 0, saida)
        self.assertEqual(json.loads(bl), {"src/a.c": 1})


if __name__ == "__main__":
    unittest.main()
