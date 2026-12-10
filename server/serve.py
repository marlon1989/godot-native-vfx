"""Servidor local: serve a página e o wasm de build/web, as pastas vfx/ e shaders/, lista essas pastas,
grava vfx/<nome>.json (PUT) e avisa por SSE quando um JSON muda."""
import argparse
import email.utils
import functools
import hashlib
import http.server
import json
import os
import queue
import re
import tempfile
import threading
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WEB_DIR = ROOT / "build" / "web"
VFX_DIR = ROOT / "vfx"
SHADERS_DIR = ROOT / "shaders"
MAX_BODY = 1 << 20
MAX_DISCARD = 8 << 20
SAVE_PATH = re.compile(r"/vfx/([a-z_][a-z0-9_]{0,62})\.json")
RESERVED = re.compile(r"(con|nul|aux|prn|com[1-9]|lpt[1-9])")
LISTINGS = {"/vfx/": "*.json", "/shaders/": "*.fs"}
SAVE_LOCK = threading.Lock()


class PreconditionError(Exception):
    pass


def etag_bytes(data):
    return f'"{hashlib.sha256(data).hexdigest()}"'


def not_modified_since(value, mtime):
    try:
        since = email.utils.parsedate_to_datetime(value)
    except (TypeError, IndexError, OverflowError, ValueError):
        return False
    if since.tzinfo is None:
        since = since.replace(tzinfo=timezone.utc)
    modified = datetime.fromtimestamp(mtime, timezone.utc).replace(microsecond=0)
    return since.tzinfo is timezone.utc and modified <= since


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
            except FileNotFoundError:
                pass
        return found

    def poll(self):
        now = self._scan()
        changed = [name for name, mtime in now.items() if self.seen.get(name) != mtime]
        self.seen = now
        return changed

    def run(self, interval=0.25, *, stop=None):
        stop = stop if stop is not None else threading.Event()
        while not stop.wait(interval):
            for name in self.poll():
                for q in list(self.listeners):
                    q.put(name)


class Handler(http.server.SimpleHTTPRequestHandler):
    extensions_map = {
        **http.server.SimpleHTTPRequestHandler.extensions_map,
        ".wasm": "application/wasm",
        ".data": "application/octet-stream",
    }

    def __init__(self, *args, folders, watcher, **kwargs):
        self.folders = folders
        self.watcher = watcher
        super().__init__(*args, **kwargs)

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()

    def translate_path(self, path):
        for prefix, folder in self.folders.items():
            if path.startswith(prefix):
                local = super().translate_path(path[len(prefix) - 1:])
                return str(Path(folder) / Path(local).relative_to(self.directory))
        return super().translate_path(path)

    def do_GET(self):
        if self.path == "/events":
            self.stream_events()
        elif self.path in LISTINGS:
            self.send_listing(self.path)
        elif (m := SAVE_PATH.fullmatch(self.path)):
            self.send_vfx_file(m.group(1), True)
        else:
            super().do_GET()

    def do_HEAD(self):
        if (m := SAVE_PATH.fullmatch(self.path)):
            self.send_vfx_file(m.group(1), False)
        else:
            super().do_HEAD()

    def send_vfx_file(self, name, send_body):
        if RESERVED.fullmatch(name):
            return self.send_error(404)
        target = Path(self.folders["/vfx/"]) / (name + ".json")
        try:
            with SAVE_LOCK, target.open("rb") as effect:
                data = effect.read()
                mtime = os.fstat(effect.fileno()).st_mtime
        except OSError:
            return self.send_error(404)
        etag = etag_bytes(data)
        modified = self.date_time_string(mtime)
        since = self.headers.get("If-Modified-Since")
        if since and "If-None-Match" not in self.headers and not_modified_since(since, mtime):
            self.send_response(304)
            self.send_header("ETag", etag)
            self.send_header("Last-Modified", modified)
            return self.end_headers()
        return self.send_json(data, etag, send_body, modified)

    def send_json(self, body, etag=None, send_body=True, modified=None):
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        if etag is not None:
            self.send_header("ETag", etag)
        if modified is not None:
            self.send_header("Last-Modified", modified)
        self.end_headers()
        if send_body:
            self.wfile.write(body)

    def send_listing(self, prefix):
        names = sorted(p.name for p in Path(self.folders[prefix]).glob(LISTINGS[prefix]) if p.is_file())
        body = json.dumps(names).encode()
        self.send_json(body)

    def read_put_body(self, valid_name):
        length = self.headers.get("Content-Length", "")
        if not (length.isascii() and length.isdigit()):
            self.close_connection = True
            self.send_error(411, "Content-Length obrigatório")
            return None
        if not valid_name:
            self.discard_body(int(length))
            self.send_error(400, "nome de efeito inválido")
            return None
        if int(length) > MAX_BODY:
            self.discard_body(int(length))
            self.send_error(413, "efeito grande demais")
            return None
        body = self.rfile.read(int(length))
        try:
            json.loads(body, parse_constant=refuse_constant)
        except ValueError:
            self.send_error(400, "JSON inválido")
            return None
        return body

    def do_PUT(self):
        m = SAVE_PATH.fullmatch(self.path)
        valid_name = bool(m and not RESERVED.fullmatch(m.group(1)))
        body = self.read_put_body(valid_name)
        if body is None:
            return
        target = Path(self.folders["/vfx/"]) / (m.group(1) + ".json")
        if_match = self.headers.get("If-Match")
        exclusive = self.headers.get("If-None-Match") == "*"
        try:
            new_etag = save_with_preconditions(target, body, if_match, exclusive)
        except FileExistsError:
            return self.send_error(412, "efeito já existe")
        except PreconditionError as e:
            return self.send_error(412, str(e))
        self.send_response(204)
        self.send_header("ETag", new_etag)
        self.end_headers()

    def discard_body(self, length):
        """Lê e descarta o corpo recusado: fechar com bytes sem ler vira RST no Windows e o cliente não recebe o 413.
        Acima de MAX_DISCARD só responde e fecha."""
        self.close_connection = True
        left = length if length <= MAX_DISCARD else 0
        while left > 0:
            chunk = self.rfile.read(min(left, 1 << 16))
            if not chunk:
                break
            left -= len(chunk)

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
                    msg = b": ping\n\n"
                self.wfile.write(msg)
                self.wfile.flush()
        except OSError:
            pass
        finally:
            self.watcher.listeners.remove(q)


def refuse_constant(name):
    raise ValueError(name)


def save_atomically(target, body, exclusive=False):
    """Grava num temporário da mesma pasta e troca: quem lê vê o arquivo antigo ou o novo, nunca pela metade."""
    fd, tmp = tempfile.mkstemp(dir=target.parent, suffix=".tmp")
    try:
        with os.fdopen(fd, "wb") as f:
            f.write(body)
        if exclusive:
            os.link(tmp, target)
        else:
            os.replace(tmp, target)
    finally:
        Path(tmp).unlink(missing_ok=True)


def save_with_preconditions(target, body, if_match, exclusive):
    with SAVE_LOCK:
        if if_match is not None and exclusive:
            raise PreconditionError("pré-condições conflitantes")
        if if_match is not None:
            if not target.is_file() or etag_bytes(target.read_bytes()) != if_match:
                raise PreconditionError("efeito mudou em disco")
        save_atomically(target, body, exclusive)
        return etag_bytes(body)


def make_server(port, web_dir, vfx_dir, shaders_dir):
    watcher = Watcher(vfx_dir, shaders_dir)
    folders = {"/vfx/": vfx_dir, "/shaders/": shaders_dir}
    handler = functools.partial(Handler, directory=str(web_dir), folders=folders, watcher=watcher)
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
