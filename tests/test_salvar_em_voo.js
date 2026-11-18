// N1: salvar() durante uma troca de efeito em voo (irPara ou abrir, ainda no aplicar) não grava o efeito que o runtime
// ainda não aceitou no arquivo de ARQUIVO. Depois da troca, salvar() volta a gravar.
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const WEB = path.join(__dirname, "..", "web");
const esperar = () => new Promise((r) => setImmediate(r));

const JSON_A = JSON.stringify({ id: "a", duration: 30, seed: 1, layers: [] });
const JSON_B = JSON.stringify({ id: "b", duration: 90, seed: 1, layers: [] });
const SALVO_A = '{\n  "id": "a",\n  "duration": 30,\n  "seed": 1,\n  "layers": []\n}';

const resposta = (texto) => ({ ok: true, status: 200, text: async () => texto, json: async () => JSON.parse(texto) });

function harness() {
  const h = { puts: [], fila: [], elementos: {}, acabar: null };
  const el = () => ({ style: {}, options: [], hidden: false, value: "", textContent: "", append(o) { this.options.push(o); } });
  h.ctx = {
    setTimeout, clearTimeout, requestAnimationFrame: (cb) => cb(),
    fetch: (url, op) => {
      if (op && op.method === "PUT") { h.puts.push(url); return Promise.resolve(resposta("")); }
      if (url === "/vfx/") return Promise.resolve(resposta("[]"));
      return new Promise((ok) => h.fila.push({ url, ok })); // GET do arquivo: o teste responde quando quiser
    },
    document: { getElementById: (id) => (h.elementos[id] ||= el()), querySelectorAll: () => [], addEventListener() {} },
    window: {}, EventSource: class {}, Option: class { constructor(t, v) { this.textContent = t; this.value = v; } },
    Module: { ccall: (nome) => (nome === "vfx_last_error" ? "" : 0) },
  };
  vm.createContext(h.ctx);
  const html = fs.readFileSync(path.join(WEB, "shell.html"), "utf8");
  for (const m of html.matchAll(/<script\s+src="([^"]+)"\s*>\s*<\/script>/g)) {
    vm.runInContext(fs.readFileSync(path.join(WEB, m[1]), "utf8"), h.ctx, { filename: m[1] });
  }
  Object.assign(h.ctx, { montarPainel() {}, montarTimeline() {}, marcarCampo() {}, abrirSecoes() {}, rolarAte() {}, atualizarMarcador() {} });
  // aplicar segura a troca até o teste decidir: é o intervalo em que salvar() não pode gravar.
  h.ctx.aplicar = () => new Promise((r, j) => { h.acabar = () => r(true); h.rejeitar = (e) => j(e); });
  return h;
}

function comA(h) {
  h.ctx.efeito = JSON.parse(JSON_A);
  h.ctx.salvo = SALVO_A;
  h.ctx.ARQUIVO = "a.json";
  return h;
}

test("N1a: salvar() durante irPara em voo não faz PUT; depois da troca, grava o efeito novo em a.json", async () => {
  const h = comA(harness());
  const p = h.ctx.irPara(JSON_B);
  await esperar();
  h.ctx.salvar();
  await esperar();
  assert.deepEqual(h.puts, [], "nenhum PUT com o efeito em voo");
  assert.ok(h.ctx.document.getElementById("erroTexto").textContent.includes("aguarde"), h.ctx.document.getElementById("erroTexto").textContent);
  h.acabar();
  await p;
  h.ctx.salvar();
  await esperar();
  assert.deepEqual(h.puts, ["/vfx/a.json"], "o PUT vai para o arquivo atual, depois da troca");
});

test("N1c: aplicar rejeitado no irPara devolve o contador a zero; salvo não muda no voo e salvar() volta a gravar", async () => {
  const h = comA(harness());
  const p = h.ctx.irPara(JSON_B);
  await esperar();
  assert.equal(h.ctx.salvo, SALVO_A, "salvo não muda no voo");
  h.rejeitar(new Error("falha do runtime"));
  await esperar(); // o restauro de irPara fica pendente no harness: não se espera p
  await esperar();
  h.ctx.salvar();
  await esperar();
  assert.deepEqual(h.puts, ["/vfx/a.json"], "o contador voltou a zero: salvar grava o efeito de antes em a.json");
});

test("N1b: salvar() durante abrir(b) em voo (no aplicar) não faz PUT em b.json", async () => {
  const h = comA(harness());
  const p = h.ctx.abrir("b.json");
  await esperar();
  h.fila[0].ok(resposta(JSON_B));
  await esperar();
  h.ctx.salvar();
  await esperar();
  assert.deepEqual(h.puts, [], "nenhum PUT em b.json com o texto em voo");
  h.acabar();
  await p;
  h.ctx.salvar();
  await esperar();
  assert.deepEqual(h.puts, ["/vfx/b.json"]);
});
