"""Gera um bundle estatico da demo web (sem server/serve.py) em build/demo/."""
import json
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WEB_BUILD = ROOT / "build" / "web"
DEMO_DIR = ROOT / "build" / "demo"
DEMO_DEFAULT = "fogos_artificio_3d.json"
DEMO_OMIT = {"teste.json"}

SHIM_JS = """(function () {
  var origFetch = window.fetch.bind(window);
  function resolveDemoUrl(input) {
    var raw = typeof input === "string" ? input : input.url;
    var url = new URL(raw, window.location.href);
    if (url.origin !== window.location.origin) return null;
    if (url.pathname === "/vfx/" || url.pathname === "/vfx") return "./vfx/index.json";
    if (url.pathname.indexOf("/vfx/") === 0) return "./vfx/" + url.pathname.slice(5);
    if (url.pathname === "/shaders/" || url.pathname === "/shaders") return "./shaders/index.json";
    if (url.pathname.indexOf("/shaders/") === 0) return "./shaders/" + url.pathname.slice(9);
    return null;
  }
  window.fetch = function (input, init) {
    var method = ((init && init.method) || "GET").toUpperCase();
    var mapped = resolveDemoUrl(input);
    if (mapped && method !== "GET" && method !== "HEAD") {
      return Promise.resolve(new Response(
        JSON.stringify({ error: "Demo estatica (somente leitura): use Exportar cena." }),
        { status: 405, headers: { "Content-Type": "application/json" } }
      ));
    }
    return mapped ? origFetch(mapped, init) : origFetch(input, init);
  };
  var OrigES = window.EventSource;
  window.EventSource = function (url) {
    if (String(url).indexOf("/events") >= 0) {
      return { onmessage: null, onerror: null, addEventListener: function () {}, close: function () {} };
    }
    return new OrigES(url);
  };
})();
"""


def copiar_web(origem: Path, destino: Path) -> None:
    if not (origem / "index.html").is_file() or not (origem / "index.wasm").is_file():
        raise FileNotFoundError(f"Build web ausente em {origem}. Rode: cmake --workflow --preset web")
    if destino.exists():
        shutil.rmtree(destino)
    destino.mkdir(parents=True, exist_ok=True)
    for nome in ("index.html", "index.js", "index.wasm", "index.data"):
        arq = origem / nome
        if arq.is_file():
            shutil.copy2(arq, destino / nome)
    for js in sorted(origem.glob("*.js")):
        if js.name != "index.js":
            shutil.copy2(js, destino / js.name)


def copiar_listagem(origem: Path, destino: Path, padrao: str, omit=None, primeiro=None) -> int:
    destino.mkdir(parents=True, exist_ok=True)
    nomes = []
    ignorar = set(omit or ())
    for arq in sorted(origem.glob(padrao)):
        if arq.is_file() and arq.name not in ignorar:
            shutil.copy2(arq, destino / arq.name)
            nomes.append(arq.name)
    if primeiro in nomes:
        nomes.remove(primeiro)
        nomes.insert(0, primeiro)
    (destino / "index.json").write_text(json.dumps(nomes, indent=2) + "\n", encoding="utf-8")
    return len(nomes)


def injetar_shim(destino: Path) -> None:
    (destino / "demo_shim.js").write_text(SHIM_JS, encoding="utf-8")
    html_path = destino / "index.html"
    html = html_path.read_text(encoding="utf-8")
    novo, n = re.subn(r'(<script\s+src=["\']?efeito\.js["\']?\s*></script>)', r'<script src="demo_shim.js"></script>\1', html, count=1)
    if n != 1:
        raise RuntimeError("Nao encontrei a tag script de efeito.js em index.html")
    html_path.write_text(novo, encoding="utf-8")


def main() -> int:
    destino = Path(sys.argv[1]) if len(sys.argv) > 1 else DEMO_DIR
    copiar_web(WEB_BUILD, destino)
    n_vfx = copiar_listagem(ROOT / "vfx", destino / "vfx", "*.json", omit=DEMO_OMIT, primeiro=DEMO_DEFAULT)
    n_sh = copiar_listagem(ROOT / "shaders", destino / "shaders", "*.fs")
    injetar_shim(destino)
    print(f"Demo estatica gerada em {destino} ({n_vfx} efeitos, {n_sh} shaders)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
