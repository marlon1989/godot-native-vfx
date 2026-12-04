"""D1: EXPORTED_FUNCTIONS do CMake e os ccall de web/*.js não podem divergir."""
import re
import unittest
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
CAMADAS = {
    "flipbook": "flipbook", "particles": "particles", "particles3d": "particles",
    "flash": "flash", "shader": "shader", "trail": "trail", "trail3d": "trail", "screen": "screen",
}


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

    def test_shell_tem_favicon_e_botoes_de_fechar(self):
        shell = (RAIZ / "web" / "shell.html").read_text(encoding="utf-8")
        self.assertRegex(shell, r'<link rel="icon" href="data:,">')
        self.assertRegex(shell, r'<div id="erro"[^>]*>\s*<[^>]+ id="erroTexto"[^>]*>[^<]*</[^>]+>\s*<button id="fecharErro"')
        self.assertRegex(shell, r'<button id="fecharTira"[^>]*>Fechar tira</button>')
        self.assertRegex(shell, r'#rolotira:not\(:has\(#tira\[src\]\)\)\s*\+\s*#fecharTira\s*\{[^}]*display:\s*none')

    def test_shell_separa_erro_e_fixa_o_topo_do_painel(self):
        shell = (RAIZ / "web" / "shell.html").read_text(encoding="utf-8")
        erro = re.search(r'#erro\s*\{([^}]+)\}', shell).group(1)
        self.assertNotRegex(erro, r'position:\s*fixed')
        self.assertRegex(erro, r'display:\s*none')
        topo = re.search(r'\.topo-fixo\s*\{([^}]+)\}', shell)
        self.assertIsNotNone(topo)
        for regra in (r'position:\s*sticky', r'top:\s*0', r'background:\s*#222', r'z-index:\s*2'):
            self.assertRegex(topo.group(1), regra)
        self.assertRegex(shell, r'(?s)<div id="painel">\s*<div class="topo-fixo">\s*'
                         r'<div class="topo">(?:(?!</div>).)*</div>\s*'
                         r'<div class="topo">(?:(?!</div>).)*</div>\s*</div>')

    def test_toda_camada_tem_fundo_no_painel_e_timeline(self):
        vfx_json = (RAIZ / "src" / "vfx_json.c").read_text(encoding="utf-8")
        tipos_c = set(re.findall(r'(?:PARSE_TYPED_LAYER\(\s*|strcmp\(type,\s*)"([^"]+)"', vfx_json))
        self.assertEqual(tipos_c, set(CAMADAS), "tipo de camada do parser C sem mapeamento de cor em CAMADAS")
        shell = (RAIZ / "web" / "shell.html").read_text(encoding="utf-8")
        regras = {}
        for seletores, declaracoes in re.findall(r"([^{}]+)\{([^{}]*)\}", shell):
            for seletor in seletores.split(","):
                regras[seletor.strip()] = declaracoes
        for tipo, cor in CAMADAS.items():
            for seletor in (f"#painel summary.{tipo}", f"#timeline .{tipo}"):
                with self.subTest(tipo=tipo, seletor=seletor):
                    self.assertIn(seletor, regras, f"{tipo} sem regra em {seletor}")
                    self.assertRegex(regras[seletor], rf"background:\s*var\(--{cor}\)")

    def test_extrator_le_nomes(self):
        self.assertEqual(exportados('"-sEXPORTED_FUNCTIONS=_main,_a,_b"'), {"a", "b"})
        self.assertEqual(chamados(['Module.ccall("x", null, [], []); ccall( \'y\''] ), {"x", "y"})

    def test_extrator_le_script_com_atributos(self):
        html = ('<script type="module" src="a.js"></script>\n'
                '<script defer src="b.js"></script>\n'
                '<script src="c.js" defer></script>\n'
                '<script>var x = 1;</script>\n')
        self.assertEqual(scripts_carregados(html), ["a.js", "b.js", "c.js"])

    def test_schema_tem_dica_no_painel(self):
        params_c = (RAIZ / "src" / "vfx_params.c").read_text(encoding="utf-8")
        paths = re.findall(r'\("([^"]+)",\s*\d+\)', params_c)
        caminhos = {path.split(".")[0] for path in paths}
        self.assertTrue(caminhos, "nenhum caminho lido dos descritores em src/vfx_params.c")
        painel = (RAIZ / "web" / "painel.js").read_text(encoding="utf-8")
        bloco = re.search(r"var DICAS = \{([^}]+)\};", painel)
        self.assertIsNotNone(bloco, "bloco DICAS ausente em web/painel.js")
        dicas = set(re.findall(r"\b(\w+)\s*:", bloco.group(1)))
        self.assertEqual(sorted(caminhos - dicas), [], "parâmetro do SCHEMA sem dica em DICAS")

    def test_timeline_cobre_tipos_do_parser(self):
        vfx_json = (RAIZ / "src" / "vfx_json.c").read_text(encoding="utf-8")
        tipos_c = set(re.findall(r'(?:PARSE_TYPED_LAYER\(\s*|strcmp\(type,\s*)"([^"]+)"', vfx_json))
        timeline = (RAIZ / "web" / "timeline.js").read_text(encoding="utf-8")
        bloco = re.search(r"var TIPOS_DE_CAMADA = \[([^\]]+)\];", timeline)
        self.assertIsNotNone(bloco, "TIPOS_DE_CAMADA ausente em web/timeline.js")
        tipos_js = set(re.findall(r'"([^"]+)"', bloco.group(1)))
        self.assertEqual(sorted(tipos_c - tipos_js), [], "tipo do parser C ausente em TIPOS_DE_CAMADA")

    def test_comparador_contraste_e_rotulos_do_topo(self):
        shell = (RAIZ / "web" / "shell.html").read_text(encoding="utf-8")
        self.assertRegex(shell, r'<button id="capturar"[^>]*>Tira rápida</button>')
        self.assertRegex(shell, r'<button id="exportar"[^>]*>Exportar cena</button>')
        self.assertRegex(shell, r'#painel\s+#compararImpacto\s*>\s*summary\s*\{[^}]*color:\s*#eee[^}]*background:\s*#333')
        self.assertRegex(shell, r'#painel\s+#compararImpacto\s+label\s*\{[^}]*grid-template-columns:\s*1fr')


if __name__ == "__main__":
    unittest.main()
