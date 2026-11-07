// Fila de mudar() (app.js) vista pela timeline: a camada adicionada fica selecionada mesmo com edição em voo antes dela.
// Contexto vm como em test_low_c.js; o fetch dos shaders é respondido aqui (drenar), na ordem em que chega.
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const RAIZ = path.join(__dirname, "..");
const esperar = () => new Promise((r) => setImmediate(r));
const resposta = (texto, ok = true) => ({ ok, status: ok ? 200 : 404, text: async () => texto });
const efeitoJson = (layers = []) => JSON.stringify({ id: "a", duration: 60, seed: 1, layers });
const SHADER = { type: "shader", start: 0, shader: "onda" };

function harness(texto) {
  const h = { fila: [] }, elementos = {};
  const el = () => ({ style: {}, options: [], hidden: false, value: "", textContent: "", append(o) { this.options.push(o); } });
  h.ctx = {
    setTimeout, clearTimeout, requestAnimationFrame: (cb) => cb(),
    fetch: (url) => new Promise((ok) => h.fila.push({ url, ok })),
    document: { getElementById: (id) => (elementos[id] ||= el()), querySelectorAll: () => [], addEventListener() {} },
    window: {}, EventSource: class {},
    Option: class { constructor(t, v) { this.textContent = t; this.value = v; } },
    Module: { ccall: (nome) => (nome === "vfx_last_error" ? "" : 0) },
  };
  vm.createContext(h.ctx);
  for (const f of ["efeito.js", "timeline.js", "app.js"]) {
    vm.runInContext(fs.readFileSync(path.join(RAIZ, "web", f), "utf8"), h.ctx, { filename: f });
  }
  h.ctx.montarPainel = () => {}; // painel.js (que define estas e marcarCampo) não entra no contexto
  h.ctx.marcarCampo = () => {};
  h.ctx.montarTimeline = () => {};
  h.ctx.abrirSecoes = () => {};
  h.ctx.rolarAte = () => {};
  h.ctx.efeito = JSON.parse(texto);
  h.ctx.salvo = "";
  h.ctx.ARQUIVO = "a.json";
  return h;
}

// Espera a fila de edições andar até o fim, respondendo cada fetch de shader com um fonte qualquer.
async function drenar(h) {
  for (let i = 0; i < 20; i++) {
    await esperar();
    h.fila.splice(0).forEach((p) => p.ok(resposta("fonte")));
  }
  await h.ctx.filaDeEdicoes;
}

test("adicionar: com uma edição em voo antes dela na fila, a camada nova é a selecionada", async () => {
  const h = harness(efeitoJson());
  h.ctx.editar(() => { h.ctx.efeito.layers.push(SHADER); }); // A: o shader espera o fetch
  await esperar();
  h.ctx.acoesDaTimeline.adicionar("flash");                  // B entra na fila atrás de A
  await drenar(h);
  assert.equal(h.ctx.efeito.layers.length, 2, "A e B estão no efeito");
  assert.equal(h.ctx.efeito.layers[1].type, "flash", "a camada nova é a de B");
  assert.equal(h.ctx.selecionada, 1, "a selecionada é a camada nova, não a de antes");
});

test("adicionar numa timeline vazia: a única camada fica selecionada", async () => {
  const h = harness(efeitoJson());
  h.ctx.acoesDaTimeline.adicionar("flash");
  await drenar(h);
  assert.equal(h.ctx.efeito.layers.length, 1);
  assert.equal(h.ctx.selecionada, 0);
});
