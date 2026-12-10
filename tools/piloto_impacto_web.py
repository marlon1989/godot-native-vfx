"""Percorre o editor WASM pelo Chromium e guarda as evidências do piloto."""

import json
from contextlib import suppress
from io import BytesIO

from PIL import Image, ImageChops
from playwright.sync_api import Error as PlaywrightError
from playwright.sync_api import expect, sync_playwright


EFEITO_A = "piloto_a"
EFEITO_B = "piloto_b"
DESTINO = f"vfx/piloto/{EFEITO_B}"
PERFIL = {"duration": 60, "seed": 17, "camera": {"position": [0, 2, 6], "target": [0, 0, 0], "fov": 50}}


def verificar_ativo(pagina, nome):
    expect(pagina.locator("#arquivoAtivoImpacto")).to_have_text(f"Arquivo ativo: {nome}.json")
    expect(pagina.locator("#criarVariante")).to_be_enabled()


def nomear(pagina, seletor, nome):
    pagina.once("dialog", lambda dialogo: dialogo.accept(nome))
    pagina.locator(seletor).click()
    verificar_ativo(pagina, nome)


def salvar(pagina, nome):
    expect(pagina.locator("#naosalvo")).to_be_visible()
    with pagina.expect_response(
        lambda r: r.request.method == "PUT" and r.url.endswith(f"/vfx/{nome}.json")
    ) as resposta:
        pagina.locator("#salvar").click()
    if resposta.value.status != 204:
        raise RuntimeError(f"Salvamento de {nome} retornou HTTP {resposta.value.status}")
    expect(pagina.locator("#naosalvo")).to_be_hidden()
    verificar_ativo(pagina, nome)


def alterar_cor(pagina):
    camada = pagina.locator('#campos details[data-camada="0"]')
    camada.locator("summary").click()
    azul = camada.locator('[data-campo="color.b"] input')
    azul.fill("2")
    azul.press("Tab")


def capturar(pagina, posicao, nome, saida):
    figura = pagina.locator(f"#comparacao{posicao - 1}")
    figura.get_by_role("button", name=f"Capturar na posição {posicao}").click()
    expect(figura.locator("figcaption")).to_have_text(f"{nome}.json")
    dados = figura.locator("img").evaluate(
        """async img => Array.from(new Uint8Array(await (await fetch(img.src)).arrayBuffer()))"""
    )
    png = bytes(dados)
    (saida / f"{nome}.png").write_bytes(png)
    with Image.open(BytesIO(png)) as imagem:
        return imagem.convert("RGB")


def ler_salvo(pagina, nome):
    resposta = pagina.request.get(f"/vfx/{nome}.json")
    if resposta.status != 200:
        raise RuntimeError(f"Leitura de {nome} retornou HTTP {resposta.status}")
    return resposta.json()


def verificar_tiras(pagina, tiras, saida):
    originais = ler_salvo(pagina, EFEITO_A), ler_salvo(pagina, EFEITO_B)
    perfis = [{chave: efeito[chave] for chave in ("duration", "camera", "seed")} for efeito in originais]
    cores = [efeito["layers"][0]["color"] for efeito in originais]
    if perfis != [PERFIL, PERFIL]:
        raise RuntimeError(f"As variantes precisam preservar o perfil do piloto: {PERFIL}")
    if cores[0] == cores[1] or cores[1][2] != 2:
        raise RuntimeError("A variante salva não contém a alteração de cor feita no painel")
    primeira, segunda = tiras
    if primeira.size != segunda.size:
        raise RuntimeError(f"As dimensões das tiras divergem: {primeira.size} e {segunda.size}")
    if any(all(minimo == maximo for minimo, maximo in tira.getextrema()) for tira in tiras):
        raise RuntimeError("Uma das tiras não contém variação de pixels")
    diferenca = ImageChops.difference(primeira, segunda)
    vermelho, verde, azul = diferenca.split()
    maior_canal = ImageChops.lighter(ImageChops.lighter(vermelho, verde), azul)
    alterados = sum(maior_canal.histogram()[9:])
    if alterados < 100:
        raise RuntimeError(f"As tiras precisam diferir em pelo menos 100 pixels; encontrados {alterados}")
    dados = {"perfil": perfis[0], "cores": cores, "dimensoes": primeira.size, "pixels_alterados": alterados}
    (saida / "tiras.json").write_text(json.dumps(dados, indent=2) + "\n", encoding="utf-8")


def alternar_variantes(pagina):
    seletor = pagina.locator("#efeitos")
    for nome in (EFEITO_A, EFEITO_B):
        seletor.select_option(f"{nome}.json")
        verificar_ativo(pagina, nome)
        for indice, esperado in enumerate((EFEITO_A, EFEITO_B)):
            expect(pagina.locator(f"#comparacao{indice} figcaption")).to_have_text(f"{esperado}.json")


def exportar(pagina, saida):
    pagina.locator("#destinoImpacto").fill(DESTINO)
    expect(pagina.locator("#estadoImpacto")).to_contain_text(f"res://{DESTINO}/")
    with pagina.expect_download() as download:
        pagina.locator("#exportarImpacto").click()
    arquivo = f"{EFEITO_B}.zip"
    if download.value.suggested_filename != arquivo:
        raise RuntimeError(f"Exportação selecionada: esperado {arquivo}, recebido {download.value.suggested_filename}")
    caminho = saida / arquivo
    download.value.save_as(caminho)
    return caminho


def percorrer_editor(pagina, url, saida):
    pagina.goto(url, wait_until="domcontentloaded")
    pagina.wait_for_function("typeof document.getElementById('novoImpacto').onclick === 'function'")
    pagina.locator("#compararImpacto summary").click()
    nomear(pagina, "#novoImpacto", EFEITO_A)
    salvar(pagina, EFEITO_A)
    tira_a = capturar(pagina, 1, EFEITO_A, saida)
    nomear(pagina, "#criarVariante", EFEITO_B)
    expect(pagina.locator("#varianteCriada")).to_have_text(f"Variante salva: {EFEITO_B}")
    alterar_cor(pagina)
    salvar(pagina, EFEITO_B)
    tira_b = capturar(pagina, 2, EFEITO_B, saida)
    verificar_tiras(pagina, (tira_a, tira_b), saida)
    alternar_variantes(pagina)
    pacote = exportar(pagina, saida)
    expect(pagina.locator("#erroTexto")).to_have_text("")
    pagina.locator("#compararImpacto").screenshot(path=saida / "comparador.png")
    return pacote


def executar_navegador(url, saida):
    with sync_playwright() as playwright, (saida / "navegador.log").open("w", encoding="utf-8") as log:
        navegador = playwright.chromium.launch(args=["--enable-unsafe-swiftshader", "--use-angle=swiftshader"])
        pagina = navegador.new_page(base_url=url, viewport={"width": 1440, "height": 960})
        erros = []
        print(f"Chromium {navegador.version}", file=log, flush=True)
        pagina.on("console", lambda msg: print(f"{msg.type}: {msg.text}", file=log, flush=True))
        pagina.on("pageerror", lambda erro: erros.append(str(erro)))
        try:
            pacote = percorrer_editor(pagina, url, saida)
            if erros:
                raise RuntimeError("Erros de JavaScript no navegador: " + ", ".join(erros))
            return pacote
        except Exception:
            with suppress(PlaywrightError):
                pagina.screenshot(path=saida / "erro-navegador.png", timeout=3000)
            raise
        finally:
            for erro in erros:
                print(f"pageerror: {erro}", file=log)
            navegador.close()
