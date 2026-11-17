// Lote 2: blinda as costuras DOM dos controles de palco e da captura de tira.
"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const WEB = path.join(__dirname, "..", "web");

function harness(captureSize = 4) {
  const h = { calls: [], created: [], revoked: [], elements: {} };
  const element = () => ({ style: {}, options: [], hidden: false, selectedIndex: 0, src: "", textContent: "" });
  const ccall = (name, type, args, values) => {
    h.calls.push({ name, type, args, values });
    if (name === "vfx_capture_strip") return captureSize;
    if (name === "vfx_strip_png") return 2;
    return 0;
  };
  h.ctx = {
    Blob, setTimeout, clearTimeout, requestAnimationFrame() {}, fetch() {}, confirm: () => true,
    Module: { HEAPU8: Uint8Array.from([90, 91, 1, 2, 3, 4, 92]), ccall },
    URL: { revokeObjectURL: (url) => h.revoked.push(url), createObjectURL: (blob) => { h.created.push(blob); return "blob:nova"; } },
    document: { getElementById: (id) => (h.elements[id] ||= element()), querySelectorAll: () => [], addEventListener() {} },
    window: {}, EventSource: class {}, Option: class {}, marcarCampo() {}, naoSalvoEm: () => false,
  };
  vm.createContext(h.ctx);
  for (const file of ["app.js", "painel.js"]) vm.runInContext(fs.readFileSync(path.join(WEB, file), "utf8"), h.ctx, { filename: file });
  h.ctx.marcarCampo = () => {};
  return h;
}

test("fundo e alvo enviam os três índices selecionados ao runtime", () => {
  const h = harness();
  h.ctx.ligarControles();
  for (const [id, name] of [["fundo", "stage_set_background"], ["alvo", "stage_set_target"]]) {
    for (const index of [0, 1, 2]) {
      h.elements[id].selectedIndex = index;
      h.elements[id].onchange({ target: h.elements[id] });
      const call = h.calls.at(-1);
      assert.equal(call.name, name);
      assert.equal(call.type, null);
      assert.deepEqual([...call.args], ["number"]);
      assert.deepEqual([...call.values], [index]);
    }
  }
});

test("captura bem-sucedida revoga a URL anterior e publica a fatia PNG exata", async () => {
  const h = harness();
  h.ctx.document.getElementById("tira").src = "blob:anterior";
  h.elements.capturar.onclick();
  assert.deepEqual(h.calls.slice(-2).map((call) => call.name), ["vfx_capture_strip", "vfx_strip_png"]);
  assert.deepEqual([...h.calls.at(-2).values], [12, 1]);
  assert.deepEqual(h.revoked, ["blob:anterior"]);
  assert.equal(h.created[0].type, "image/png");
  assert.deepEqual([...new Uint8Array(await h.created[0].arrayBuffer())], [1, 2, 3, 4]);
  assert.equal(h.elements.tira.src, "blob:nova");
});

test("captura sem bytes mostra erro e não consulta nem publica o PNG", () => {
  const h = harness(0);
  h.elements.capturar.onclick();
  assert.equal(h.elements.erro.textContent, "captura falhou");
  assert.equal(h.elements.erro.style.display, "block");
  assert.deepEqual(h.calls.map((call) => call.name), ["vfx_capture_strip"]);
  assert.equal(h.created.length, 0);
});

test("definirCaminho: ajustar length remove length_seconds da camada trail3d", () => {
  const h = harness();
  const camada = { type: "trail3d", length_seconds: 0.5 };
  h.ctx.definirCaminho(camada, "length", 120);
  assert.equal(camada.length, 120);
  assert.equal("length_seconds" in camada, false);
  const outra = { type: "trail3d", length_seconds: 0.5 };
  h.ctx.definirCaminho(outra, "life", 30);
  assert.equal(outra.length_seconds, 0.5, "outros caminhos preservam length_seconds");
});

test("dicaDoCampo: speed usa px/s em 2D e m/s em particles3d", () => {
  const h = harness();
  assert.equal(h.ctx.dicaDoCampo("particles", "speed"), "velocidade em px/s");
  assert.equal(h.ctx.dicaDoCampo("particles3d", "speed"), "velocidade em m/s");
  assert.equal(h.ctx.dicaDoCampo("particles3d", "radial_accel"), "aceleração radial em m/s² (afasta/atrai)");
  assert.equal(h.ctx.dicaDoCampo("trail3d", "length"), "segmentos guardados na fita");
});
