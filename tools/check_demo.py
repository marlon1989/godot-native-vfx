"""Smoke test headless da demo web estatica (build/demo) com Chromium/Playwright e screenshot."""
import functools
import http.server
import io
import sys
import threading
from pathlib import Path

from PIL import Image
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parent.parent
DEMO_DIR = ROOT / "build" / "demo"
SHOT_PATH = ROOT / "build" / "demo_check.png"


class QuietHandler(http.server.SimpleHTTPRequestHandler):
    extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map, ".wasm": "application/wasm"}

    def log_message(self, fmt, *args):
        return


def iniciar_servidor(pasta: Path):
    handler = functools.partial(QuietHandler, directory=str(pasta))
    srv = http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler)
    thread = threading.Thread(target=srv.serve_forever, daemon=True)
    thread.start()
    return srv


def verificar_canvas_nao_vazio(png_bytes: bytes) -> tuple[float, float]:
    img = Image.open(io.BytesIO(png_bytes)).convert("RGB")
    raw = img.get_flattened_data() if hasattr(img, "get_flattened_data") else img.getdata()
    pixels = list(raw)
    base = pixels[0]
    diferentes = sum(1 for r, g, b in pixels if abs(r - base[0]) + abs(g - base[1]) + abs(b - base[2]) > 24)
    nao_pretos = sum(1 for r, g, b in pixels if r > 12 or g > 12 or b > 12)
    total = max(1, len(pixels))
    return nao_pretos / total, diferentes / total


def executar(url: str, shot: Path) -> None:
    erros = []
    args = ["--use-gl=angle", "--use-angle=swiftshader-webgl", "--enable-unsafe-swiftshader", "--ignore-gpu-blocklist"]
    with sync_playwright() as p:
        with p.chromium.launch(headless=True, args=args) as browser:
            page = browser.new_page(viewport={"width": 1280, "height": 720})
            page.on("pageerror", lambda err: erros.append(f"pageerror: {err}"))
            page.on("console", lambda msg: erros.append(f"console.error: {msg.text}") if msg.type == "error" else None)
            page.goto(url, wait_until="domcontentloaded", timeout=30000)
            page.wait_for_function("() => document.querySelectorAll('#efeitos option').length > 0", timeout=30000)
            page.wait_for_timeout(1500)
            canvas = page.locator("#canvas")
            box = canvas.bounding_box()
            if not box or box["width"] <= 0 or box["height"] <= 0:
                raise RuntimeError(f"Canvas invalido ou invisivel: {box}")
            shot.parent.mkdir(parents=True, exist_ok=True)
            canvas_png = canvas.screenshot()
            fracao, contraste = verificar_canvas_nao_vazio(canvas_png)
            page.screenshot(path=str(shot))
            if fracao < 0.005 or contraste < 0.005:
                raise RuntimeError(
                    f"Canvas parece vazio ou cor solida ({fracao:.2%} nao-pretos, {contraste:.2%} diferentes do canto)"
                )
            if erros:
                raise RuntimeError("Erros no navegador:\n" + "\n".join(erros))
            print(f"OK demo: canvas {int(box['width'])}x{int(box['height'])}, {contraste:.2%} contraste, screenshot={shot}")


def main() -> int:
    pasta = Path(sys.argv[1]) if len(sys.argv) > 1 else DEMO_DIR
    shot = Path(sys.argv[2]) if len(sys.argv) > 2 else SHOT_PATH
    if not (pasta / "index.html").is_file():
        raise FileNotFoundError(f"Demo ausente em {pasta}. Rode: python tools/build_demo.py")
    srv = iniciar_servidor(pasta)
    try:
        executar(f"http://127.0.0.1:{srv.server_address[1]}/", shot)
    finally:
        srv.shutdown()
        srv.server_close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
