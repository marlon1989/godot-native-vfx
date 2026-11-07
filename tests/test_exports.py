"""D1: EXPORTED_FUNCTIONS do CMake e os ccall de web/*.js não podem divergir."""
import re
import unittest
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent


def exportados(cmake):
    m = re.search(r"-sEXPORTED_FUNCTIONS=([^\"\s]+)", cmake)
    return {n.lstrip("_") for n in m.group(1).split(",")} - {"main"}


def chamados(textos):
    return {n for t in textos for n in re.findall(r"ccall\(\s*[\"'](\w+)[\"']", t)}


def scripts_carregados(html):
    return re.findall(r"<script\b[^>]*\ssrc=[\"']([^\"']+)[\"']", html)


class ExportsTest(unittest.TestCase):
    def setUp(self):
        self.exp = exportados((RAIZ / "CMakeLists.txt").read_text(encoding="utf-8"))
        self.cha = chamados(p.read_text(encoding="utf-8") for p in sorted((RAIZ / "web").glob("*.js")))

    def test_todo_ccall_esta_exportado(self):
        self.assertEqual(sorted(self.cha - self.exp), [], "ccall sem export quebra no wasm")

    def test_todo_export_tem_ccall(self):
        self.assertEqual(sorted(self.exp - self.cha), [], "export sem ccall é código morto")

    def test_shell_carrega_todo_js(self):
        shell = (RAIZ / "web" / "shell.html").read_text(encoding="utf-8")
        carregados = set(scripts_carregados(shell))
        arquivos = {p.name for p in (RAIZ / "web").glob("*.js")}
        self.assertEqual(sorted(arquivos - carregados), [], "web/*.js copiado mas nunca carregado")
        self.assertEqual(sorted(carregados - arquivos), [], "<script src> sem arquivo em web/")

    def test_extrator_le_nomes(self):
        self.assertEqual(exportados('"-sEXPORTED_FUNCTIONS=_main,_a,_b"'), {"a", "b"})
        self.assertEqual(chamados(['Module.ccall("x", null, [], []); ccall( \'y\''] ), {"x", "y"})

    def test_extrator_le_script_com_atributos(self):
        html = ('<script type="module" src="a.js"></script>\n'
                '<script defer src="b.js"></script>\n'
                '<script src="c.js" defer></script>\n'
                '<script>var x = 1;</script>\n')
        self.assertEqual(scripts_carregados(html), ["a.js", "b.js", "c.js"])


if __name__ == "__main__":
    unittest.main()
