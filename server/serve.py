"""Servidor local: serve a página e o wasm de build/web, as pastas vfx/ e shaders/ e avisa por SSE quando um JSON muda."""
import argparse
import functools
import http.server
import queue
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WEB_DIR = ROOT / "build" / "web"
VFX_DIR = ROOT / "vfx"
SHADERS_DIR = ROOT / "shaders"


class Watcher:
    """Polling de mtime dos vfx/*.json e shaders/*.fs; entrega o nome de cada arquivo alterado aos ouvintes
    ("teste.json", "shaders/onda_choque.fs")."""

    def __init__(self, vfx_dir, shaders_dir):
        self.vfx_dir = Path(vfx_dir)
        self.shaders_dir = Path(shaders_dir)
        self.listeners = []
        self.seen = self._scan()

    def _scan(self):
        found = {}
        files = [(p, p.name) for p in self.vfx_dir.glob("*.json")]
        files += [(p, "shaders/" + p.name) for p in self.shaders_dir.glob("*.fs")]
        for p, name in files:
            try:
                found[name] = p.stat().st_mtime_ns
            except FileNotFoundError:  # apagado entre o glob e o stat
                pass
        return found

    def poll(self):
        now = self._scan()
        changed = [name for name, mtime in now.items() if self.seen.get(name) != mtime]
        self.seen = now
        return changed

    def run(self, interval=0.25):
        while True:
            time.sleep(interval)
            for name in self.poll():
                for q in list(self.listeners):
                    q.put(name)


class Handler(http.server.SimpleHTTPRequestHandler):
    extensions_map = {
        **http.server.SimpleHTTPRequestHandler.extensions_map,
        ".wasm": "application/wasm",
        ".data": "application/octet-stream",
    }

    def __init__(self, *args, vfx_dir, shaders_dir, watcher, **kwargs):
        self.folders = {"/vfx/": vfx_dir, "/shaders/": shaders_dir}
        self.watcher = watcher
        super().__init__(*args, **kwargs)

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def translate_path(self, path):
        for prefix, folder in self.folders.items():
            if path.startswith(prefix):
                local = super().translate_path(path[len(prefix) - 1:])  # saneado contra ../, sob self.directory
                return str(Path(folder) / Path(local).relative_to(self.directory))
        return super().translate_path(path)

    def do_GET(self):
        if self.path == "/events":
            self.stream_events()
        else:
            super().do_GET()

    def stream_events(self):
        q = queue.Queue()
        self.watcher.listeners.append(q)
        self.send_response(200)
        self.send_header("Content-Type", "text/event-stream")
        self.end_headers()
        try:
            self.wfile.write(b": ok\n\n")
            self.wfile.flush()
            while True:
                try:
                    msg = b"data: " + q.get(timeout=15).encode() + b"\n\n"
                except queue.Empty:
                    msg = b": ping\n\n"  # detecta cliente que saiu
                self.wfile.write(msg)
                self.wfile.flush()
        except OSError:
            pass
        finally:
            self.watcher.listeners.remove(q)


def make_server(port, web_dir, vfx_dir, shaders_dir):
    watcher = Watcher(vfx_dir, shaders_dir)
    handler = functools.partial(Handler, directory=str(web_dir), vfx_dir=vfx_dir,
                                shaders_dir=shaders_dir, watcher=watcher)
    server = http.server.ThreadingHTTPServer(("127.0.0.1", port), handler)
    server.daemon_threads = True
    return server, watcher


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", type=int, default=8765)
    args = parser.parse_args()
    server, watcher = make_server(args.port, WEB_DIR, VFX_DIR, SHADERS_DIR)
    threading.Thread(target=watcher.run, daemon=True).start()
    print(f"Servindo {WEB_DIR}, {VFX_DIR} e {SHADERS_DIR} em http://127.0.0.1:{args.port}/", flush=True)
    server.serve_forever()


if __name__ == "__main__":
    main()
