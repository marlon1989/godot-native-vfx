"""Fases 1 e 4: o servidor serve vfx/, avisa por SSE quando um arquivo muda, lista pastas e salva efeitos."""
import hashlib
import http.client
import json
import os
import socket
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
            w = serve.Watcher(d, d)
            self.assertEqual(w.poll(), [])
            bump_mtime(f)
            self.assertEqual(w.poll(), ["teste.json"])
            self.assertEqual(w.poll(), [])

class ServerTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.vfx = Path(self.tmp.name) / "vfx"
        self.vfx.mkdir()
        self.shaders = Path(self.tmp.name) / "shaders"
        self.shaders.mkdir()
        (self.shaders / "onda.fs").write_text("void main() {}")
        (Path(self.tmp.name) / "segredo.txt").write_text("segredo")
        (self.vfx / "teste.json").write_text('{"id": "a"}')
        web = Path(self.tmp.name) / "web"
        web.mkdir()
        self.server, self.watcher = serve.make_server(0, web, self.vfx, self.shaders)
        self.port = self.server.server_address[1]
        threading.Thread(
            target=self.server.serve_forever, kwargs={"poll_interval": 0.01}, daemon=True
        ).start()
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
        resp.fp.readline()
        resp.fp.readline()
        bump_mtime(self.vfx / "teste.json")
        self.assertEqual(resp.fp.readline(), b"data: teste.json\n")

    def test_serves_shaders_folder(self):
        conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=5)
        conn.request("GET", "/shaders/onda.fs")
        resp = conn.getresponse()
        self.assertEqual(resp.status, 200)
        self.assertEqual(resp.read(), b"void main() {}")

    def test_shaders_refuses_dotdot(self):
        for path in ("/shaders/../segredo.txt", "/shaders/%2e%2e/segredo.txt", "/shaders/../vfx/teste.json"):
            conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=5)
            conn.request("GET", path)
            resp = conn.getresponse()
            self.assertEqual(resp.status, 404, path)
            resp.read()

    def test_events_emit_changed_shader_name(self):
        conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=5)
        conn.request("GET", "/events")
        resp = conn.getresponse()
        resp.fp.readline()
        resp.fp.readline()
        bump_mtime(self.shaders / "onda.fs")
        self.assertEqual(resp.fp.readline(), b"data: shaders/onda.fs\n")

    def request(self, method, path, body=None):
        status, _, data = self.request_meta(method, path, (body, {}))
        return status, data

    def request_meta(self, method, path, extra=None):
        body, headers = extra or (None, {})
        conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=5)
        try:
            conn.request(method, path, body=body, headers=headers)
            resp = conn.getresponse()
            return resp.status, dict(resp.getheaders()), resp.read()
        finally:
            conn.close()

    def test_put_saves_body_atomically(self):
        replaced = []
        real = os.replace

        def spy(src, dst):
            replaced.append((Path(src), Path(dst)))
            real(src, dst)

        serve.os.replace = spy
        try:
            status, _ = self.request("PUT", "/vfx/novo.json", b'{"id": "novo"}')
            status2, _ = self.request("PUT", "/vfx/teste.json", b'{"id": "b"}')
        finally:
            serve.os.replace = real
        self.assertEqual((status, status2), (204, 204))
        self.assertEqual((self.vfx / "novo.json").read_bytes(), b'{"id": "novo"}')
        self.assertEqual((self.vfx / "teste.json").read_bytes(), b'{"id": "b"}')
        self.assertEqual(sorted(p.name for p in self.vfx.iterdir()), ["novo.json", "teste.json"])
        self.assertEqual(len(replaced), 2)
        for src, dst in replaced:
            self.assertEqual(src.parent, dst.parent)
            self.assertNotEqual(src, dst)

    def test_put_refuses_bad_names(self):
        before = sorted(os.listdir(self.tmp.name))
        for name in ("../segredo", "%2e%2e/segredo", "%2e%2e%2fsegredo", "a-b", "1abc", "", "sub/x", "a%20b", "Teste", "TESTE", "con", "nul", "aux", "prn", "com1", "lpt9"):
            status, _ = self.request("PUT", "/vfx/" + name + ".json", b"{}")
            self.assertEqual(status, 400, name)
        status, _ = self.request("PUT", "/vfx/x.txt", b"{}")
        self.assertEqual(status, 400)
        self.assertEqual(sorted(os.listdir(self.tmp.name)), before)
        self.assertEqual(sorted(p.name for p in self.vfx.iterdir()), ["teste.json"])
        self.assertEqual((self.vfx / "teste.json").read_text(), '{"id": "a"}')

    def test_put_create_only_does_not_overwrite(self):
        conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=5)
        for status, body in ((204, b'{"id":"novo"}'), (412, b'{"id":"outro"}')):
            conn.request("PUT", "/vfx/novo.json", body, {"If-None-Match": "*"})
            response = conn.getresponse()
            self.assertEqual(response.status, status)
            response.read()
        conn.close()
        self.assertEqual((self.vfx / "novo.json").read_bytes(), b'{"id":"novo"}')

    def test_put_refuses_non_json(self):
        for body in (b"isto nao e json", b"", b'{"a":', b"NaN", bytes([0xFF, 0xFE, 0x00])):
            status, _ = self.request("PUT", "/vfx/ruim.json", body)
            self.assertEqual(status, 400, body)
        self.assertFalse((self.vfx / "ruim.json").exists())

    def test_put_limits_body_size(self):
        limit = 1 << 20
        ok = b'"' + b"a" * (limit - 2) + b'"'
        status, _ = self.request("PUT", "/vfx/cabe.json", ok)
        self.assertEqual((status, len(ok)), (204, limit))
        status, _ = self.request("PUT", "/vfx/grande.json", ok + b" ")
        self.assertEqual(status, 413)
        self.assertFalse((self.vfx / "grande.json").exists())
        for _ in range(3):
            status, _ = self.request("PUT", "/vfx/grande.json", b'"' + b"a" * (6 << 20) + b'"')
            self.assertEqual(status, 413)
            status, _ = self.request("PUT", "/vfx/Grande.json", b'"' + b"a" * (6 << 20) + b'"')
            self.assertEqual(status, 400)

    def test_put_refuses_bad_content_length(self):
        for value in (bytes([0xB2]), b"abc", b"-1"):
            sock = socket.create_connection(("127.0.0.1", self.port), timeout=5)
            sock.sendall(b"PUT /vfx/x.json HTTP/1.1\r\nHost: a\r\nContent-Length: " + value + b"\r\n\r\n{}")
            status = sock.recv(64).split(b" ")[1]
            sock.close()
            self.assertIn(status, (b"400", b"411"), value)
        self.assertFalse((self.vfx / "x.json").exists())

    def test_get_folder_lists_only_matching_files(self):
        (self.vfx / "outro.json").write_text("{}")
        (self.vfx / "nota.txt").write_text("x")
        (self.vfx / "pasta.json").mkdir()
        status, data = self.request("GET", "/vfx/")
        self.assertEqual(status, 200)
        self.assertEqual(json.loads(data), ["outro.json", "teste.json"])
        status, data = self.request("GET", "/shaders/")
        self.assertEqual(json.loads(data), ["onda.fs"])

    def test_get_and_head_return_sha256_etag_and_reject_reserved(self):
        expected = '"' + hashlib.sha256(b'{"id": "a"}').hexdigest() + '"'
        st_get, h_get, body_get = self.request_meta("GET", "/vfx/teste.json")
        st_head, h_head, body_head = self.request_meta("HEAD", "/vfx/teste.json")
        self.assertEqual((st_get, st_head), (200, 200))
        self.assertEqual(body_get, b'{"id": "a"}')
        self.assertEqual(body_head, b"")
        self.assertEqual(h_get.get("ETag"), expected)
        self.assertEqual(h_head.get("ETag"), expected)
        st_res, _, _ = self.request_meta("GET", "/vfx/con.json")
        st_res_h, _, _ = self.request_meta("HEAD", "/vfx/con.json")
        self.assertEqual((st_res, st_res_h), (404, 404))

    def test_get_and_head_preserve_last_modified_and_conditional_read(self):
        path = "/vfx/teste.json"
        target = self.vfx / "teste.json"
        os.utime(target, (1704067200, 1704067200))
        _, headers, body = self.request_meta("GET", path)
        modified = "Mon, 01 Jan 2024 00:00:00 GMT"
        self.assertEqual(headers.get("Last-Modified"), modified)
        self.assertEqual(body, b'{"id": "a"}')
        for method in ("GET", "HEAD"):
            with self.subTest(method=method):
                status, cached, data = self.request_meta(method, path, (None, {"If-Modified-Since": modified}))
                self.assertEqual((status, cached.get("ETag"), data), (304, headers["ETag"], b""))
        target.write_bytes(b'{"id": "b"}')
        os.utime(target, (1704067201, 1704067201))
        status, fresh, data = self.request_meta("GET", path, (None, {"If-Modified-Since": modified}))
        self.assertEqual((status, data), (200, b'{"id": "b"}'))
        self.assertNotEqual(fresh.get("ETag"), headers["ETag"])

    def test_put_if_match_valid_stale_missing_and_conflicting(self):
        _, h_get, _ = self.request_meta("GET", "/vfx/teste.json")
        etag1 = h_get["ETag"]
        st_ok, h_put, _ = self.request_meta("PUT", "/vfx/teste.json", (b'{"id": "b"}', {"If-Match": etag1}))
        etag2 = h_put.get("ETag")
        self.assertEqual(st_ok, 204)
        self.assertEqual(etag2, '"' + hashlib.sha256(b'{"id": "b"}').hexdigest() + '"')
        self.assertNotEqual(etag2, etag1)
        st_stale, _, _ = self.request_meta("PUT", "/vfx/teste.json", (b'{"id": "c"}', {"If-Match": etag1}))
        self.assertEqual(st_stale, 412)
        self.assertEqual((self.vfx / "teste.json").read_bytes(), b'{"id": "b"}')
        st_miss, _, _ = self.request_meta("PUT", "/vfx/ausente.json", (b"{}", {"If-Match": etag2}))
        self.assertEqual(st_miss, 412)
        self.assertFalse((self.vfx / "ausente.json").exists())
        st_both, _, _ = self.request_meta("PUT", "/vfx/teste.json", (b'{"id": "d"}', {"If-Match": etag2, "If-None-Match": "*"}))
        self.assertEqual(st_both, 412)
        self.assertEqual((self.vfx / "teste.json").read_bytes(), b'{"id": "b"}')

    def test_concurrent_puts_with_same_if_match_linearize(self):
        _, h_get, _ = self.request_meta("GET", "/vfx/teste.json")
        etag1 = h_get["ETag"]
        barrier = threading.Barrier(2)
        results = []

        def worker(payload):
            barrier.wait(timeout=5)
            st, _, _ = self.request_meta("PUT", "/vfx/teste.json", (payload, {"If-Match": etag1}))
            results.append(st)

        t1 = threading.Thread(target=worker, args=(b'{"id": "t1"}',))
        t2 = threading.Thread(target=worker, args=(b'{"id": "t2"}',))
        t1.start()
        t2.start()
        t1.join(timeout=5)
        t2.join(timeout=5)
        self.assertEqual(sorted(results), [204, 412])
        self.assertIn((self.vfx / "teste.json").read_bytes(), (b'{"id": "t1"}', b'{"id": "t2"}'))

if __name__ == "__main__":
    unittest.main()
