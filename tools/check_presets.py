"""Valida presets em vfx/: parse C, render em multiplos frames (Chromium headless) e export Godot para jogo."""
import argparse
import functools
import http.server
import io
import json
import subprocess
import sys
import threading
from pathlib import Path

from PIL import Image
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parent.parent
DEMO_DIR = ROOT / "build" / "demo"
OUT_DIR = ROOT / "build" / "presets"
PARSE_CHECK = ROOT / "build" / "desktop" / ("parse_check.exe" if sys.platform == "win32" else "parse_check")
MIN_CONTRASTE_PICO = 0.02


class QuietHandler(http.server.SimpleHTTPRequestHandler):
    extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map, ".wasm": "application/wasm"}

    def log_message(self, fmt, *args):
        return


def iniciar_servidor(pasta: Path):
    srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(QuietHandler, directory=str(pasta)))
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    return srv


def metrica_contraste(png_bytes: bytes) -> float:
    img = Image.open(io.BytesIO(png_bytes)).convert("RGB")
    raw = img.get_flattened_data() if hasattr(img, "get_flattened_data") else img.getdata()
    pixels = list(raw)
    base_r = sorted(p[0] for p in pixels[::17])[len(pixels[::17]) // 2]
    base_g = sorted(p[1] for p in pixels[::17])[len(pixels[::17]) // 2]
    base_b = sorted(p[2] for p in pixels[::17])[len(pixels[::17]) // 2]
    dif = sum(1 for r, g, b in pixels if abs(r - base_r) + abs(g - base_g) + abs(b - base_b) > 24)
    return dif / max(1, len(pixels))


def checar_parse(arquivos: list[Path]) -> None:
    if not PARSE_CHECK.is_file():
        raise FileNotFoundError(
            f"parse_check ausente em {PARSE_CHECK}. Compile desktop antes ou use --skip-parse-check."
        )
    for arq in arquivos:
        r = subprocess.run([str(PARSE_CHECK), str(arq)], cwd=ROOT, capture_output=True, text=True)
        if r.returncode != 0:
            raise RuntimeError(f"parse_check falhou em {arq.name}: {r.stdout}{r.stderr}")
        print(f"OK parse: {arq.name}")


def esperar_efeito(page, nome: str, info: dict) -> None:
    page.select_option("#efeitos", nome)
    page.wait_for_function(
        "([n, id]) => aberturasEmVoo === 0 && !emAbertura && ARQUIVO === n && efeito && efeito.id === id",
        arg=[nome, info["id"]],
        timeout=15000,
    )
    page.evaluate("() => new Promise(r => requestAnimationFrame(() => requestAnimationFrame(r)))")


def checar_export_godot(page, nome: str, info: dict) -> str:
    if info.get("color_space") != "linear":
        return "skip(srgb)"
    opcoes = {"paraJogo": True, "prefixoRes": f"res://vfx/{info['id']}/"}
    res = page.evaluate(
        """(opts) => {
            const p = GodotExportZip.prepararGodot(efeito, lerAssetRuntime, opts);
            const td = new TextDecoder();
            return (p.entradas || []).map(e => ({
                nome: e.nome,
                ehCena: e.nome.endsWith('.tscn') && td.decode(e.dados).includes('[gd_scene')
            }));
        }""",
        opcoes,
    )
    if not any(item["ehCena"] for item in res):
        raise RuntimeError(f"Export Godot de {nome} nao gerou .tscn valido: {res}")
    return f"export_ok({len(res)} files)"


def frames_alvo(duracao: int) -> list[int]:
    return sorted({max(1, min(4, duracao - 1)), max(1, duracao // 3), max(1, (2 * duracao) // 3)})


def validar_preset(page, nome: str, out_dir: Path) -> None:
    info = json.loads((ROOT / "vfx" / nome).read_text(encoding="utf-8"))
    esperar_efeito(page, nome, info)
    duracao = int(info.get("duration", 30))
    loops = {"cura_verde_3d.json", "escudo_energia_3d.json", "portal_arcano_3d.json"}
    bordas = {0, duracao - 1} if nome in loops else set()
    frames = sorted(bordas.union(frames_alvo(max(2, duracao))))
    melhor_c, melhor_f, melhor_png = -1.0, frames[0], b""
    for f in frames:
        page.evaluate(
            f"() => {{ Module._vfx_pause(1); Module._vfx_seek({f}); return new Promise(r => requestAnimationFrame(() => requestAnimationFrame(r))); }}"
        )
        png = page.locator("#canvas").screenshot()
        c = metrica_contraste(png)
        if f in bordas and c < MIN_CONTRASTE_PICO:
            raise RuntimeError(f"Loop sem contraste em {nome}, quadro {f}: {c:.2%}")
        if c > melhor_c:
            melhor_c, melhor_f, melhor_png = c, f, png
    if melhor_c < MIN_CONTRASTE_PICO:
        raise RuntimeError(f"Contraste insuficiente em {nome}: pico={melhor_c:.2%} (minimo {MIN_CONTRASTE_PICO:.0%})")
    (out_dir / (Path(nome).stem + ".png")).write_bytes(melhor_png)
    erro_ui = page.evaluate("() => { const e = document.getElementById('erro'); return e && getComputedStyle(e).display !== 'none' ? e.textContent : ''; }")
    if erro_ui:
        raise RuntimeError(f"Banner de erro visivel em {nome}: {erro_ui}")
    export_msg = checar_export_godot(page, nome, info)
    print(f"OK preset: {nome:26s} pico_frame={melhor_f:2d} contraste={melhor_c:5.2%} {export_msg}")


def validar_no_browser(url: str, nomes: list[str], out_dir: Path) -> None:
    out_dir.mkdir(parents=True, exist_ok=True)
    args = ["--use-gl=angle", "--use-angle=swiftshader-webgl", "--enable-unsafe-swiftshader", "--ignore-gpu-blocklist"]
    erros = []
    with sync_playwright() as p:
        with p.chromium.launch(headless=True, args=args) as browser:
            page = browser.new_page(viewport={"width": 1280, "height": 720})
            page.on("pageerror", lambda err: erros.append(f"pageerror: {err}"))
            page.on("console", lambda msg: erros.append(f"console.error: {msg.text}") if msg.type == "error" else None)
            page.goto(url, wait_until="domcontentloaded", timeout=30000)
            page.wait_for_function("() => typeof efeito !== 'undefined' && efeito && !aberturasEmVoo && ARQUIVO", timeout=30000)
            if page.evaluate("() => Module.FS.analyzePath('/sprites/demo').exists"):
                raise RuntimeError("A demo pública contém recursos locais de referência")
            for nome in nomes:
                validar_preset(page, nome, out_dir)
    if erros:
        raise RuntimeError("Erros no navegador:\n" + "\n".join(erros))


def selecionar_arquivos(nomes: list[str], incluir_todos: bool) -> list[Path]:
    filtro = set(nomes)
    saida = []
    for p in sorted((ROOT / "vfx").glob("*.json")):
        if filtro and (p.name not in filtro and p.stem not in filtro):
            continue
        if not filtro and not incluir_todos:
            if json.loads(p.read_text(encoding="utf-8")).get("color_space") != "linear":
                continue
        saida.append(p)
    return saida


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("presets", nargs="*", help="Nomes de presets (padrao: todos os linear)")
    parser.add_argument("--all", action="store_true", help="Inclui presets srgb")
    parser.add_argument("--skip-parse-check", action="store_true", help="Pula parse_check (apenas quando ja rodou em outro job)")
    args = parser.parse_args()
    arquivos = selecionar_arquivos(args.presets, args.all)
    if not arquivos:
        raise SystemExit("Nenhum preset encontrado.")
    if not args.skip_parse_check:
        checar_parse(arquivos)
    if not (DEMO_DIR / "index.html").is_file():
        raise FileNotFoundError(f"Demo ausente em {DEMO_DIR}. Rode: python tools/build_demo.py")
    listagem = set(json.loads((DEMO_DIR / "vfx" / "index.json").read_text(encoding="utf-8")))
    nomes_demo = [p.name for p in arquivos if p.name in listagem]
    srv = iniciar_servidor(DEMO_DIR)
    try:
        validar_no_browser(f"http://127.0.0.1:{srv.server_address[1]}/", nomes_demo, OUT_DIR)
    finally:
        srv.shutdown()
        srv.server_close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
