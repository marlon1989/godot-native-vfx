"""Fase 1: o servidor serve vfx/ e avisa por SSE quando um arquivo muda."""
import http.client
import os
import sys
import tempfile
import threading
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "server"))
import serve  # noqa: E402


def bump_mtime(path):
    st = path.stat()
    os.utime(path, ns=(st.st_atime_ns, st.st_mtime_ns + 5_000_000_000))


class WatcherTest(unittest.TestCase):
    def test_poll_detects_mtime_change(self):
        with tempfile.TemporaryDirectory() as d:
            f = Path(d) / "teste.json"
            f.write_text("{}")
            w = serve.Watcher(d)
            self.assertEqual(w.poll(), [])
            bump_mtime(f)
            self.assertEqual(w.poll(), ["teste.json"])
            self.assertEqual(w.poll(), [])


class ServerTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.vfx = Path(self.tmp.name) / "vfx"
        self.vfx.mkdir()
        (self.vfx / "teste.json").write_text('{"id": "a"}')
        web = Path(self.tmp.name) / "web"
        web.mkdir()
        self.server, self.watcher = serve.make_server(0, web, self.vfx)
        self.port = self.server.server_address[1]
        threading.Thread(target=self.server.serve_forever, daemon=True).start()
        threading.Thread(target=self.watcher.run, args=(0.02,), daemon=True).start()

    def tearDown(self):
        self.server.shutdown()
        self.server.server_close()
        self.tmp.cleanup()

    def test_serves_vfx_folder(self):
        conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=5)
        conn.request("GET", "/vfx/teste.json")
        resp = conn.getresponse()
        self.assertEqual(resp.status, 200)
        self.assertEqual(resp.read(), b'{"id": "a"}')

    def test_events_emit_changed_file_name(self):
        conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=5)
        conn.request("GET", "/events")
        resp = conn.getresponse()
        self.assertEqual(resp.getheader("Content-Type"), "text/event-stream")
        resp.fp.readline()  # comentário inicial ": ok"
        resp.fp.readline()
        bump_mtime(self.vfx / "teste.json")
        self.assertEqual(resp.fp.readline(), b"data: teste.json\n")


if __name__ == "__main__":
    unittest.main()
