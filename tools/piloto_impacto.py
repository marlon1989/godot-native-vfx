"""Executa a verificação técnica do Marco 2 com dados descartáveis."""
import argparse
import hashlib
import json
import subprocess
import tempfile
from contextlib import contextmanager
from pathlib import Path
from threading import Event, Thread
from time import perf_counter
from zipfile import BadZipFile

from playwright.sync_api import Error as PlaywrightError

from server.serve import SHADERS_DIR, WEB_DIR, make_server
from tools.piloto_impacto_godot import extrair_variante, verificar_disparos
from tools.piloto_impacto_web import DESTINO, EFEITO_A, EFEITO_B, executar_navegador


@contextmanager
def servidor_piloto(pasta):
    vfx = pasta / "vfx"
    vfx.mkdir()
    servidor, observador = make_server(0, WEB_DIR, vfx, SHADERS_DIR)
    parar = Event()
    eventos = Thread(target=observador.run, kwargs={"stop": parar})
    http = Thread(target=servidor.serve_forever, kwargs={"poll_interval": 0.1})
    with servidor:
        eventos.start()
        http.start()
        try:
            yield f"http://127.0.0.1:{servidor.server_port}/"
        finally:
            parar.set()
            servidor.shutdown()
            eventos.join()
            http.join()


def verificar_ambiente(godot):
    for nome in ("index.html", "index.js", "index.wasm", "index.data"):
        if not (WEB_DIR / nome).is_file():
            raise FileNotFoundError(f"Compile primeiro com cmake --workflow --preset web; falta {WEB_DIR / nome}")
    versao = subprocess.check_output([str(godot), "--version"], text=True, timeout=10).strip()
    if not versao.startswith("4.7.2.stable.official."):
        raise ValueError(f"O Marco 2 usa Godot 4.7.2 oficial; encontrado {versao!r}")
    return versao


def executar_piloto(godot, saida):
    inicio = perf_counter()
    versao = verificar_ambiente(godot)
    with tempfile.TemporaryDirectory(prefix="vfx-piloto-ambiente-") as ambiente:
        pasta = Path(ambiente)
        with servidor_piloto(pasta) as url:
            zip_exportado = executar_navegador(url, saida)
        cena = extrair_variante(zip_exportado, EFEITO_B, DESTINO, pasta / "godot")
        medidas = verificar_disparos(godot, cena, pasta / "godot", saida)
    resultado = {
        "variantes": [EFEITO_A, EFEITO_B], "cena": cena, "godot": versao, "renderer": "Forward+",
        "zip_sha256": hashlib.sha256(zip_exportado.read_bytes()).hexdigest(),
        "duracao_segundos": round(perf_counter() - inicio, 2), **medidas,
    }
    (saida / "resultado.json").write_text(json.dumps(resultado, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--godot", required=True, type=Path, help="executável console do Godot 4.7.2 oficial")
    parser.add_argument("--saida", type=Path, help="diretório novo para as evidências (temporário por padrão)")
    args = parser.parse_args()
    try:
        saida = args.saida.resolve() if args.saida else Path(tempfile.mkdtemp(prefix="vfx-piloto-impacto-"))
        if args.saida:
            saida.mkdir(parents=True)
        print(f"Evidências: {saida}", flush=True)
        executar_piloto(args.godot.resolve(strict=True), saida)
    except (AssertionError, OSError, ValueError, RuntimeError, subprocess.SubprocessError, BadZipFile,
            PlaywrightError) as erro:
        parser.exit(1, f"Piloto falhou: {erro}\n")
    print(f"Piloto aprovado. Resultado: {saida / 'resultado.json'}")


if __name__ == "__main__":
    main()
