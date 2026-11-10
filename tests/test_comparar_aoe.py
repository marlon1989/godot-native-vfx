"""MF1: tools/godot_ref/comparar_aoe.py com imagens sintéticas (sem Godot): razão de área, erro-padrão, cor e saída.

Os valores esperados vêm daqui, não do script. Luma em milésimos = 299 R + 587 G + 114 B; luma(24,24,32) = 24912, então
a área exige luma >= 84912 e a máscara da cor, luma >= 44912. As seeds, camadas e quadros são os da spec do MF1.
"""
import io
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools" / "godot_ref"))
import comparar_aoe as ca  # noqa: E402

OK, FALHA, NM = "aprovado", "FALHA", "não mensurável"
FUNDO = (24, 24, 32)
CLARO = (10, 140, 0)        # luma 85170: na área; com pesos BGR 83320 e com média simples 50000, fora
ESCURO = (75, 88, 95)       # luma 84911: fora da área por 1 milésimo
BORDA_AREA = (84, 84, 92)   # luma 84912 exata: na área (limite inclusivo)
QUASE_COR = (35, 48, 55)    # luma 44911: fora da máscara da cor por 1 milésimo
BORDA_COR = (44, 44, 52)    # luma 44912 exata: na máscara da cor (limite inclusivo)
CINZA = (100, 100, 100)
SO_PESOS_COR = (5, 75, 1)   # luma 45634: na máscara; com pesos BGR 44894 e com média simples 27000, fora
SEEDS = [100000 * k + 7 for k in range(1, 25)]
QUADROS = {"Cylinder": [27, 28, 29], "ImpactFlare": [35, 40, 45], "ImpactParticles": [35, 40, 45],
           "ShockwaveGround": [35, 40, 45]}
COR = "f00000045.png"     # subitem d: <raiz>/ALL_<seed>/f00000045.png, nas 24 seeds
# Áreas do Godot = 100 ± x (pares, média 100). Soma dos quadrados dos desvios 13800: variância amostral 600,
# SE = sqrt(600 / 24) / 100 = 5% exato. Com 14000: SE amostral 5,04% e populacional 4,93%.
DESVIOS_SE_5 = [30] * 7 + [1, 1, 6, 11, 21]
DESVIOS_SE_504 = [30] * 7 + [1, 1, 1, 11, 24]


def pares(desvios):
    return [100 + x for x in desvios] + [100 - x for x in desvios]


def png(arquivo, blocos):
    """Imagem 32x32 no fundo 24,24,32 com, em sequência, n pixels de cada cor (r, g, b)."""
    px = np.tile(np.array(FUNDO, np.uint8), (1024, 1))
    i = 0
    for n, cor in blocos:
        px[i:i + n] = cor
        i += n
    arquivo.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(px.reshape(32, 32, 3), "RGB").save(arquivo)


def lado(raiz, camada, q, claros):
    """Um quadro das 24 seeds: na seed k, claros[k] pixels CLARO (na área) e mais 10 ESCURO (fora da área)."""
    for s, n in zip(SEEDS, claros):
        png(Path(raiz) / f"{camada}_{s}" / f"f{q:08d}.png", [(n, CLARO), (10, ESCURO)])


def vereditos(casos):
    """casos = [(áreas do Godot, áreas nossas)]; devolve o veredito de cada um (um quadro por caso)."""
    with tempfile.TemporaryDirectory() as t:
        g, n = Path(t, "g"), Path(t, "n")
        for q, (godot, nossa) in enumerate(casos):
            lado(g, "X", q, godot)
            lado(n, "X", q, nossa)
        return [ca.medir_area(g, n, "X", q)[0] for q in range(len(casos))]


class AreaTest(unittest.TestCase):
    def test_razao_inclusiva_em_085_e_115_fora_falha(self):
        casos = [([100] * 24, [n] * 24) for n in (85, 86, 114, 115, 84, 116)]
        self.assertEqual(vereditos(casos), [OK, OK, OK, OK, FALHA, FALHA])

    def test_seed_24_entra_na_media(self):
        self.assertEqual(vereditos([([100] * 24, [100] * 23 + [500])]), [FALHA])

    def test_erro_padrao_amostral_sobre_a_media_do_godot(self):
        casos = [([80, 120] * 12, [100] * 24), (pares(DESVIOS_SE_5), [90] * 24),
                 (pares(DESVIOS_SE_504), [110] * 24), ([0] * 24, [100] * 24)]
        self.assertEqual(vereditos(casos), [OK, OK, NM, NM])

    def test_limite_da_area_inclusivo(self):
        with tempfile.TemporaryDirectory() as t:
            for raiz in ("g", "n"):
                for s in SEEDS:
                    png(Path(t, raiz, f"X_{s}", "f00000001.png"), [(100, BORDA_AREA)])
            self.assertEqual(ca.medir_area(Path(t, "g"), Path(t, "n"), "X", 1)[0], OK)


def lado_cor(raiz, por_seed):
    """Quadro 45 do AoE01 inteiro: por_seed[k] = blocos da seed k (24 listas)."""
    for s, blocos in zip(SEEDS, por_seed):
        png(Path(raiz) / f"ALL_{s}" / COR, blocos)


def cor_seeds(nossas, godots):
    """(veredito, texto) de medir_cor com os blocos de cada seed; o Godot começa em outra posição da imagem."""
    with tempfile.TemporaryDirectory() as t:
        lado_cor(Path(t, "n"), nossas)
        lado_cor(Path(t, "g"), [[(500, FUNDO)] + b for b in godots])
        return ca.medir_cor(Path(t, "g"), Path(t, "n"))


def cor(nossa, godot):
    """O mesmo quadro nas 24 seeds de cada lado."""
    return cor_seeds([nossa] * 24, [godot] * 24)


def tom(r, n=100):
    return [(n, (r, 100, 100))]


class CorTest(unittest.TestCase):
    def test_cor_a_6_passa_a_7_falha_nos_dois_sentidos(self):
        for canal in range(3):
            for delta, esperado in [(6, OK), (-6, OK), (7, FALHA), (-7, FALHA)]:
                c = [100, 100, 100]
                c[canal] += delta
                self.assertEqual(cor([(100, tuple(c)), (20, QUASE_COR)], [(100, CINZA)])[0], esperado, (canal, delta))

    def test_mascara_de_2_pixels_divide_por_2(self):
        self.assertEqual(cor([(2, (106, 100, 100))], [(2, CINZA)])[0], OK)
        self.assertEqual(cor([(2, (107, 100, 100))], [(2, CINZA)])[0], FALHA)

    def test_limite_da_mascara_inclusivo(self):
        self.assertEqual(cor([(100, (72, 72, 76))], [(50, BORDA_COR), (50, CINZA)])[0], OK)

    def test_pesos_da_luma_na_mascara(self):
        self.assertEqual(cor([(200, (33, 68, 31))], [(100, (61, 61, 61)), (100, SO_PESOS_COR)])[0], OK)

    def test_mascara_vazia_de_qualquer_lado_nao_mensuravel(self):
        self.assertEqual(cor([(100, QUASE_COR)], [(100, CINZA)])[0], NM)
        self.assertEqual(cor([(100, CINZA)], [(100, QUASE_COR)])[0], NM)

    def test_texto_na_ordem_r_g_b(self):
        texto = cor([(100, (106, 100, 100))], [(100, CINZA)])[1]
        self.assertIn("cor nossa (106.00, 100.00, 100.00) | cor Godot (100.00, 100.00, 100.00) | "
                      "diferença (6.00, 0.00, 0.00)", texto)


class SaidaTest(unittest.TestCase):
    def test_codigo_0_aprovado_2_nao_mensuravel_1_falha(self):
        with tempfile.TemporaryDirectory() as t:
            g, n = Path(t, "g"), Path(t, "n")
            for camada, quadros in QUADROS.items():
                for q in quadros:
                    lado(g, camada, q, [80, 120] * 12)
                    lado(n, camada, q, [100] * 24)
            lado_cor(g, [[(100, CINZA)]] * 24)
            lado_cor(n, [[(100, CINZA)]] * 24)
            codigos = [self.rodar(g, n)]
            medidas = [linha.split(":")[0] for linha in self.saida.splitlines()]
            lado(g, "ShockwaveGround", 45, [0] * 24)
            codigos.append(self.rodar(g, n))
            self.assertIn(NM, self.saida)
            lado(n, "Cylinder", 27, [130] * 24)
            codigos.append(self.rodar(g, n))
        esperadas = [f"{'b' if c == 'Cylinder' else 'c'} {c} q{q}" for c, qs in QUADROS.items() for q in qs]
        self.assertEqual(medidas, esperadas + ["d AoE01 q45 (média de 24 seeds)"])
        self.assertEqual(codigos, [0, 2, 1])

    def rodar(self, g, n):
        buf = io.StringIO()
        with redirect_stdout(buf):
            r = ca.main([str(g), str(n)])
        self.saida = buf.getvalue()
        return r


class ExtraTest(unittest.TestCase):
    def test_media_nossa_varia_dentro_da_tolerancia(self):
        self.assertEqual(vereditos([([100] * 24, [100] * 23 + [400])]), [OK])

    def test_media_nossa_fracionaria_sem_arredondar(self):
        self.assertEqual(vereditos([([100] * 24, [100] * 23 + [472])]), [FALHA])

    def test_media_godot_assimetrica_nao_e_mediana(self):
        self.assertEqual(vereditos([([100] * 23 + [124], [116] * 24)]), [OK])

    def test_media_godot_fracionaria_sem_arredondar(self):
        self.assertEqual(vereditos([([100] * 22 + [111, 111], [116] * 24)]), [OK])

    def test_cor_media_fracionaria_sem_arredondar(self):
        self.assertEqual(cor([(1, (106, 100, 100)), (1, (107, 100, 100))], [(2, CINZA)])[0], FALHA)

    def test_cor_float_flipa_no_limite_exato(self):
        self.assertEqual(cor([(2, (10, 200, 200)), (1, (11, 200, 200))], [(2, (4, 200, 200)), (1, (5, 200, 200))])[0], OK)

    def test_mascara_de_1_pixel(self):
        self.assertEqual(cor([(1, (103, 100, 100))], [(1, CINZA)])[0], OK)

    def test_subitem_d_decide_o_codigo(self):
        with tempfile.TemporaryDirectory() as t:
            g, n = Path(t, "g"), Path(t, "n")
            for camada, quadros in QUADROS.items():
                for q in quadros:
                    lado(g, camada, q, [100] * 24)
                    lado(n, camada, q, [100] * 24)
            lado_cor(g, [[(100, CINZA)]] * 24)
            lado_cor(n, [tom(107)] * 24)
            buf = io.StringIO()
            with redirect_stdout(buf):
                r1 = ca.main([str(g), str(n)])
            lado_cor(n, [[(100, QUASE_COR)]] * 24)
            with redirect_stdout(buf):
                r2 = ca.main([str(g), str(n)])
        self.assertEqual((r1, r2), (1, 2))

    def test_falha_nao_interrompe_as_demais_medidas(self):
        with tempfile.TemporaryDirectory() as t:
            g, n = Path(t, "g"), Path(t, "n")
            for camada, quadros in QUADROS.items():
                for q in quadros:
                    lado(g, camada, q, [100] * 24)
                    lado(n, camada, q, [200] * 24)
            lado_cor(g, [[(100, CINZA)]] * 24)
            lado_cor(n, [[(100, CINZA)]] * 24)
            buf = io.StringIO()
            with redirect_stdout(buf):
                r = ca.main([str(g), str(n)])
        self.assertEqual((r, buf.getvalue().count("FALHA")), (1, 12))

    def test_falha_so_no_ultimo_de_area(self):
        with tempfile.TemporaryDirectory() as t:
            g, n = Path(t, "g"), Path(t, "n")
            for camada, quadros in QUADROS.items():
                for q in quadros:
                    lado(g, camada, q, [100] * 24)
                    lado(n, camada, q, [100] * 24)
            lado(n, "ShockwaveGround", 45, [200] * 24)
            lado_cor(g, [[(100, CINZA)]] * 24)
            lado_cor(n, [[(100, CINZA)]] * 24)
            with redirect_stdout(io.StringIO()):
                r = ca.main([str(g), str(n)])
        self.assertEqual(r, 1)

class CorSeedsTest(unittest.TestCase):
    """Subitem d pela média de 24 seeds: média (não ponderada por pixel) das 24 cores médias de cada lado."""

    def test_media_das_24_seeds_do_nosso_lado(self):
        # 23 seeds em 100 e a última em 244: média 106 exata (mediana 100; ponderada por pixel 217,07).
        self.assertEqual(cor_seeds([tom(100, 1)] * 23 + [tom(244)], [tom(100)] * 24)[0], OK)
        # A última com 1 pixel em 255: média 106 + 11/24 (mediana 100; ponderada por pixel 100,07).
        self.assertEqual(cor_seeds([tom(100)] * 23 + [tom(255, 1)], [tom(100)] * 24)[0], FALHA)

    def test_media_das_24_seeds_do_godot(self):
        godot = [tom(100)] * 23 + [tom(244)]
        self.assertEqual(cor_seeds([tom(100)] * 24, godot)[0], OK)
        self.assertEqual(cor_seeds([tom(99)] * 24, godot)[0], FALHA)
        self.assertEqual(cor_seeds([tom(112)] * 24, godot)[0], OK)
        self.assertEqual(cor_seeds([tom(113)] * 24, godot)[0], FALHA)

    def test_borda_exata_6_aprova_acima_falha_7_falha(self):
        # 100 + 144/24 = 106 exato; 100 + 145/24 = 106,0417 (arredondado daria 6); 12 seeds em 114: 107.
        godot = [tom(100)] * 24
        self.assertEqual(cor_seeds([tom(244)] + [tom(100)] * 23, godot)[0], OK)
        self.assertEqual(cor_seeds([tom(245)] + [tom(100)] * 23, godot)[0], FALHA)
        self.assertEqual(cor_seeds([tom(100), tom(112)] * 12, godot)[0], OK)
        self.assertEqual(cor_seeds([tom(100), tom(114)] * 12, godot)[0], FALHA)

    def test_mascara_vazia_numa_seed_nao_mensuravel(self):
        vazia = [tom(100)] * 13 + [[(100, QUASE_COR)]] + [tom(100)] * 10
        for outro in (tom(100), tom(200)):
            self.assertEqual(cor_seeds(vazia, [outro] * 24)[0], NM, outro)
            self.assertEqual(cor_seeds([outro] * 24, vazia)[0], NM, outro)

    def test_seed_1_sozinha_nao_decide(self):
        with tempfile.TemporaryDirectory() as t:
            g, n = Path(t, "g"), Path(t, "n")
            lado_cor(g, [tom(100)] * 24)
            lado_cor(n, [tom(107)] * 24)
            png(g / "ALL_1" / COR, tom(100))
            png(n / "ALL_1" / COR, tom(100))
            self.assertEqual(ca.medir_cor(g, n)[0], FALHA)
            lado_cor(n, [tom(100)] * 24)
            png(n / "ALL_1" / COR, tom(200))
            self.assertEqual(ca.medir_cor(g, n)[0], OK)

    def test_sem_a_pasta_da_seed_1_mede(self):
        self.assertEqual(cor_seeds([tom(100)] * 24, [tom(100)] * 24)[0], OK)

    def test_texto_com_medias_diferenca_e_as_24_seeds(self):
        texto = cor_seeds([tom(100)] * 23 + [tom(112)], [tom(100)] * 23 + [tom(124)])[1]
        self.assertIn("cor nossa (100.50, 100.00, 100.00) | cor Godot (101.00, 100.00, 100.00) | "
                      "diferença (0.50, 0.00, 0.00) (aceita <= 6)", texto)
        self.assertIn("24 seeds: " + ", ".join(str(s) for s in SEEDS), texto)


if __name__ == "__main__":
    unittest.main()
