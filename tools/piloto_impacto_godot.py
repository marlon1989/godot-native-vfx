"""Valida o ZIP escolhido no editor e mede dois disparos no Godot real."""
import re
import shutil
import subprocess
from pathlib import Path, PurePosixPath
from zipfile import ZipFile

from PIL import Image, ImageChops

REFERENCIA = Path(__file__).resolve().parent / "godot_ref"
PROJETO = """config_version=5

[application]
config/name="Piloto de impacto 3D"
config/features=PackedStringArray("4.7", "Forward Plus")

[display]
window/size/viewport_width=640
window/size/viewport_height=360
"""


def validar_entradas(nomes):
    if len(nomes) != len(set(nomes)):
        raise ValueError("O ZIP tem entradas duplicadas")
    for nome in nomes:
        caminho = PurePosixPath(nome)
        if not caminho.parts or caminho.is_absolute() or ".." in caminho.parts or ":" in nome or "\\" in nome:
            raise ValueError(f"Entrada inválida no ZIP: {nome}")


def validar_cor_exportada(cena):
    blocos = re.split(r"\n(?=\[)", cena)
    clarao = next((bloco for bloco in blocos if bloco.startswith('[node name="Clarão" ')), "")
    vinculo = re.search(r'^process_material\s*=\s*SubResource\("([^"]+)"\)$', clarao, re.MULTILINE)
    if not vinculo:
        raise ValueError("A cena precisa manter o material de partículas do Clarão")
    material = next((bloco for bloco in blocos if bloco.startswith("[sub_resource ")
                     and bloco.splitlines()[0].endswith(f' id="{vinculo[1]}"]')), "")
    cor = re.search(r"^color\s*=\s*Color\(([^)]+)\)$", material, re.MULTILINE)
    componentes = cor[1].split(",") if cor else []
    if len(componentes) != 4 or float(componentes[2]) != 2:
        raise ValueError("A cor do Clarão no ZIP precisa preservar o azul 2 salvo em piloto_b")


def extrair_variante(arquivo, efeito, destino, pasta):
    nome_cena = efeito + ".tscn"
    if arquivo.name != efeito + ".zip":
        raise ValueError(f"Esperava {efeito}.zip, recebi {arquivo.name}")
    with ZipFile(arquivo) as pacote:
        entradas = pacote.namelist()
        validar_entradas(entradas)
        if [nome for nome in entradas if nome.endswith(".tscn")] != [nome_cena]:
            raise ValueError(f"O ZIP precisa conter a cena {nome_cena}")
        cena = pacote.read(nome_cena).decode("utf-8")
        raiz = re.search(r'^\[node name="([^"]+)"[^\n]*\]', cena, re.MULTILINE)
        if not raiz or raiz[1] != efeito:
            raise ValueError(f"O nó raiz da cena precisa identificar {efeito}")
        prefixo = f"res://{destino}/"
        recursos = re.findall(r'^\[ext_resource .*?path="([^"]+)"', cena, re.MULTILINE)
        if not recursos or any(
            not caminho.startswith(prefixo) or caminho[len(prefixo):] not in entradas for caminho in recursos
        ):
            raise ValueError(f"Confira se os recursos da cena estão empacotados e apontam para {prefixo}")
        validar_cor_exportada(cena)
        pacote.extractall(pasta / destino)
    return prefixo + nome_cena


def executar_godot(godot, argumentos, log):
    with log.open("wb") as saida:
        processo = subprocess.run([str(godot), *argumentos], stdout=saida, stderr=subprocess.STDOUT, timeout=120)
    texto = log.read_text(encoding="utf-8", errors="replace")
    if processo.returncode or re.search(r"^\s*(?:SCRIPT )?ERROR:", texto, re.MULTILINE):
        raise RuntimeError(f"Godot falhou (exit {processo.returncode}); veja {log}")
    return texto


def pixels_alterados(baseline, quadro):
    with Image.open(quadro) as imagem:
        vermelho, verde, azul = ImageChops.difference(baseline, imagem.convert("RGB")).split()
    canal = ImageChops.lighter(ImageChops.lighter(vermelho, verde), azul)
    return sum(canal.histogram()[16:])


def medir_disparos(frames, saida):
    quadros = sorted(frames.glob("f*.png"))
    if len(quadros) < 110:
        raise RuntimeError(f"Captura incompleta do Godot ({len(quadros)} quadros)")
    with Image.open(quadros[0]) as imagem:
        baseline = imagem.convert("RGB")
    diferencas = [pixels_alterados(baseline, quadro) for quadro in quadros]
    picos = [max(intervalo, key=diferencas.__getitem__) for intervalo in (range(2, 46), range(67, 110))]
    intervalo_limpo = min(range(59, 67), key=diferencas.__getitem__)
    if diferencas[intervalo_limpo] > 10 or any(diferencas[pico] < 100 for pico in picos):
        raise RuntimeError(f"Esperava dois disparos com dissipação entre eles; pixels alterados: "
                           f"{diferencas[picos[0]]}, {diferencas[intervalo_limpo]}, {diferencas[picos[1]]}")
    for nome, indice in zip(("fundo", "disparo-1", "entre-disparos", "disparo-2"), (0, picos[0], intervalo_limpo, picos[1])):
        shutil.copyfile(quadros[indice], saida / f"godot-{nome}.png")
    return {
        "quadros_gravados": len(quadros),
        "pixels_entre_disparos": diferencas[intervalo_limpo],
        "disparos": [{"quadro": pico, "pixels_alterados": diferencas[pico]} for pico in picos],
    }


def verificar_disparos(godot, cena, pasta, saida):
    projeto = pasta / "project.godot"
    projeto.write_text(PROJETO, encoding="utf-8")
    for arquivo in ("RunMarcoImpacto.gd", "RunMarcoImpacto.tscn"):
        shutil.copyfile(REFERENCIA / arquivo, pasta / arquivo)
    executar_godot(godot, ["--headless", "--path", str(pasta), "--import"], saida / "godot-importacao.log")
    frames = pasta / "frames"
    frames.mkdir()
    argumentos = [
        "--path", str(pasta), "--rendering-method", "forward_plus", "--audio-driver", "Dummy",
        "--fixed-fps", "60", "--quit-after", "125", "--write-movie", str(frames / "f.png"),
        "res://RunMarcoImpacto.tscn", "--", cena, "--automatico",
    ]
    log = saida / "godot-execucao.log"
    texto = executar_godot(godot, argumentos, log)
    if "Forward+" not in texto:
        raise RuntimeError(f"Godot não registrou o renderer Forward+; veja {log}")
    return medir_disparos(frames, saida)
