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


class ExportsTest(unittest.TestCase):
    def setUp(self):
        self.exp = exportados((RAIZ / "CMakeLists.txt").read_text(encoding="utf-8"))
        self.cha = chamados(p.read_text(encoding="utf-8") for p in sorted((RAIZ / "web").glob("*.js")))

    def test_todo_ccall_esta_exportado(self):
        self.assertEqual(sorted(self.cha - self.exp), [], "ccall sem export quebra no wasm")

    def test_todo_export_tem_ccall(self):
        self.assertEqual(sorted(self.exp - self.cha), [], "export sem ccall é código morto")

    def test_extrator_le_nomes(self):
        self.assertEqual(exportados('"-sEXPORTED_FUNCTIONS=_main,_a,_b"'), {"a", "b"})
        self.assertEqual(chamados(['Module.ccall("x", null, [], []); ccall( \'y\''] ), {"x", "y"})


if __name__ == "__main__":
    unittest.main()
