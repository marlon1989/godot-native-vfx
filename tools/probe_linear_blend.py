"""C-H1-03: python tools/probe_linear_blend.py --use-angle=d3d11 --ignore-gpu-blocklist.

Flags sao do Chromium; nao altera instalacao/configuracao. Falha sem WebGL2/float/browser/+Inf real.
"""
import json
import re
import sys
from pathlib import Path

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parent.parent


def encode_source():
    source = (ROOT / "src/vfx_screen.c").read_text(encoding="utf-8")
    block = source.split("static const char *ENCODE_SRC =", 1)[1].split(';\n', 1)[0]
    return "".join(json.loads(s) for s in re.findall(r'"(?:[^"\\]|\\.)*"', block))


def main():
    script = (ROOT / "tools/probe_linear_blend.js").read_text(encoding="utf-8")
    with sync_playwright() as p:
        print("browser=" + p.chromium.executable_path, flush=True)
        with p.chromium.launch(headless=True, args=sys.argv[1:]) as browser:
            print("chromium=" + browser.version, flush=True)
            page = browser.new_page()
            page.add_script_tag(content=script)
            result = page.evaluate("probeLinearBlend", {"encode": encode_source()})
            print(json.dumps({k: v for k, v in result.items() if k != "rows"}))
            for row in result["rows"]:
                print(json.dumps(row))
            if any(r["before"][1] != "Infinity" for r in result["rows"] if r["mode"] == "direct-inf"):
                raise RuntimeError("Backend nao preservou +Inf na escrita inicial; esta sonda nao mede alpha sobre +Inf")


if __name__ == "__main__":
    main()
