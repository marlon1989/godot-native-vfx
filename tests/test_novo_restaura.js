// Lote G1: novo() recusado pelo runtime (ou com o aplicar que lança) volta ao estado de antes (efeito, ARQUIVO,
// salvo, selecionada), mostra o motivo, e o painel continua no efeito de antes, para as edições seguirem valendo.
// Contexto vm como em test_low_c.js; o harness é repetido aqui (test_low_c.js já passa de 450 linhas).
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");
const { canonico } = require("../web/efeito.js");

const RAIZ = path.join(__dirname, "..");
const resposta = (texto, ok = true) => ({ ok, status: ok ? 200 : 404, text: async () => texto, json: async () => JSON.parse(await texto) });
const FLASH = (start) => ({ type: "flash", start, color: "#ffffff", intensity: 1, frames: 12 });
const BASE = JSON.stringify({ id: "a", duration: 60, seed: 1, layers: [FLASH(0), FLASH(5)] });

// O runtime falso: vfx_load_json recusa o efeito que h.recusar aponta; vfx_last_error dá o motivo.
function runtime(h, nome, v) {
  if (nome === "vfx_last_error") return h.erro;
  if (nome !== "vfx_load_json") return 0;
  h.carregados.push(v[0]);
  h.erro = h.recusar(v[0]) ? "camada 0: tipo desconhecido" : "";
  return h.erro ? 1 : 0;
}

function harness(textoInicial) {
  const h = { fila: [], carregados: [], recusar: () => false, erro: "", listagem: '["a.json"]' };
  const elementos = {};
  const el = () => ({ style: {}, options: [], hidden: false, value: "", textContent: "", append(o) { this.options.push(o); } });
  h.ctx = {
    setTimeout, clearTimeout, requestAnimationFrame: (cb) => cb(),
    // a listagem responde na hora (nunca trava o teste); o resto fica pendente para o teste responder
    fetch: (url) => (url === "/vfx/" ? Promise.resolve(resposta(h.listagem)) : new Promise((ok) => h.fila.push({ url, ok }))),
    document: { getElementById: (id) => (elementos[id] ||= el()), querySelectorAll: () => [], addEventListener() {} },
    window: {}, EventSource: class { constructor() {} },
    Option: class { constructor(texto, valor) { this.textContent = texto; this.value = valor; } },
    montarPainel() {}, marcarCampo() {}, abrirSecoes() {}, rolarAte() {}, limparTira() {},
    Module: { ccall: (nome, _t, _a, v) => runtime(h, nome, v) },
  };
  vm.createContext(h.ctx);
  for (const f of ["efeito.js", "timeline.js", "carga_shaders.js", "edicao_viva.js", "historico.js", "fila.js", "abertura.js", "app.js", "app_entrada.js"]) {
    vm.runInContext(fs.readFileSync(path.join(RAIZ, "web", f), "utf8"), h.ctx, { filename: f });
  }
  h.ctx.montarTimeline = () => {}; // timeline.js define a sua; o teste não desenha a timeline
  h.ctx.efeito = JSON.parse(textoInicial);
  h.ctx.efeitoDoPainel = h.ctx.efeito; // o painel mostra o efeito de antes (como depois de um abrir)
  h.ctx.salvo = canonico(textoInicial);
  h.ctx.ARQUIVO = "a.json";
  h.ctx.selecionada = 1;
  h.ctx.confirm = () => true;
  h.ctx.prompt = () => "novo";
  h.elementos = elementos;
  return h;
}

test("novo() recusado pelo runtime: efeito, ARQUIVO, salvo e selecionada voltam aos de antes, e o motivo aparece", async () => {
  const h = harness(BASE), antes = h.ctx.efeito;
  h.recusar = (texto) => JSON.parse(texto).id === "novo";
  await h.ctx.novo();
  assert.strictEqual(h.ctx.efeito, antes, "o efeito é o de antes (o mesmo objeto)");
  assert.equal(h.ctx.ARQUIVO, "a.json", "o ARQUIVO é o de antes");
  assert.equal(h.ctx.salvo, canonico(BASE), "o salvo é o de antes");
  assert.equal(h.ctx.selecionada, 1, "a camada selecionada volta");
  assert.equal(h.ctx.document.getElementById("erroTexto").textContent, "camada 0: tipo desconhecido", "a barra mostra o motivo do runtime");
});

test("novo() recusado: efeitoDoPainel continua no efeito de antes e uma edição depois disso ainda aplica", async () => {
  const h = harness(BASE), antes = h.ctx.efeito;
  h.recusar = (texto) => JSON.parse(texto).id === "novo";
  await h.ctx.novo();
  assert.strictEqual(h.ctx.efeitoDoPainel, antes, "o painel continua no efeito de antes");
  await h.ctx.editar(() => { h.ctx.efeito.duration = 99; });
  assert.equal(h.ctx.efeito.duration, 99, "a edição foi aplicada ao objeto");
  assert.equal(JSON.parse(h.carregados.at(-1)).duration, 99, "e foi ao runtime");
});

test("novo() com o aplicar que lança (shader 404): não rejeita, volta ao estado de antes e mostra o motivo", async () => {
  const h = harness(BASE), antes = h.ctx.efeito;
  h.ctx.carregarShaders = async function () { // o novo() não tem camadas de shader: o 404 é simulado no aplicar
    if (h.ctx.efeito.id === "novo") throw new Error("shaders/onda.fs: HTTP 404");
  };
  await h.ctx.novo();
  assert.strictEqual(h.ctx.efeito, antes, "o efeito é o de antes");
  assert.equal(h.ctx.ARQUIVO, "a.json", "o ARQUIVO não ficou no novo.json");
  assert.equal(h.ctx.salvo, canonico(BASE), "o salvo é o de antes");
  assert.equal(h.ctx.document.getElementById("erroTexto").textContent, "shaders/onda.fs: HTTP 404", "a barra mostra o motivo");
  assert.equal(h.carregados.some((t) => JSON.parse(t).id === "novo"), false, "o efeito novo nunca chegou ao runtime");
});

test("novo() aceito: ARQUIVO é o novo, o salvo fica vazio e o histórico recomeça", async () => {
  const h = harness(BASE);
  h.ctx.empilharEstado(h.ctx.historico, BASE);
  await h.ctx.novo();
  assert.equal(h.ctx.efeito.id, "novo");
  assert.equal(h.ctx.ARQUIVO, "novo.json");
  assert.equal(h.ctx.salvo, "");
  assert.equal(h.ctx.historico.desfazer.length, 0, "o histórico recomeça vazio");
});

test("novo() recusado com abrir(b) em voo: volta ao a de antes do abrir, não a b.json", async () => {
  const h = harness(BASE), antes = h.ctx.efeito;
  h.recusar = (texto) => JSON.parse(texto).id === "novo";
  const B = JSON.stringify({ id: "b", duration: 9, seed: 1, layers: [{ type: "shader", start: 0, shader: "onda" }] });
  const pb = h.ctx.abrir("b.json"); await new Promise((r) => setImmediate(r));
  h.fila[0].ok(resposta(B)); await new Promise((r) => setImmediate(r)); // fila[1]: shader de b, em voo
  const pn = h.ctx.novo();
  for (let i = 0; i < 10; i++) await new Promise((r) => setImmediate(r));
  h.fila.slice(2).forEach((f) => f.ok(resposta("fonte"))); // o restauro do b (sem a correção) pede o shader do b
  await pn;
  assert.strictEqual(h.ctx.efeito, antes, "o efeito é o a de antes do abrir");
  assert.equal(h.ctx.ARQUIVO, "a.json");
  assert.equal(h.ctx.salvo, canonico(BASE));
  assert.equal(h.ctx.emAbertura, null);
  h.fila[1].ok(resposta("fonte")); await pb;
  assert.equal(h.ctx.ARQUIVO, "a.json", "o abrir superado termina sem mudar nada");
});

test("novo() recusado e o runtime recusa também o efeito de antes: o painel é remontado no efeito restaurado", async () => {
  const h = harness(BASE), antes = h.ctx.efeito;
  let montagens = 0;
  h.ctx.montarPainel = () => { montagens++; };
  h.recusar = () => true;
  await h.ctx.novo();
  assert.strictEqual(h.ctx.efeito, antes);
  assert.equal(montagens, 1, "uma remontagem (o restauro não chegou ao aplicar completo)");
  assert.equal(h.ctx.document.getElementById("erroTexto").textContent, "camada 0: tipo desconhecido");
});
