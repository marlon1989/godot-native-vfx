const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");
const { canonico } = require("../web/efeito.js");

const WEB = path.join(__dirname, "..", "web");
const esperar = () => new Promise((r) => setImmediate(r));
const resposta = (texto, ok = true) => ({ ok, status: ok ? 200 : 404, text: async () => texto, json: async () => JSON.parse(await texto) });
const elemento = () => ({ style: {}, options: [], hidden: false, value: "", textContent: "", append(o) { this.options.push(o); } });

function carregarScripts(ctx, arquivos) {
  vm.createContext(ctx);
  for (const arquivo of arquivos) {
    const fonte = fs.readFileSync(path.join(WEB, arquivo), "utf8");
    vm.runInContext(fonte, ctx, { filename: arquivo });
  }
  return ctx;
}

function chamarRuntime(h, nome, args) {
  if (nome === "vfx_last_error") return h.erro;
  if (nome === "vfx_load_shader") h.shaders.push([args[0], args[1]]);
  if (nome !== "vfx_load_json") return 0;
  h.carregados.push(args[0]);
  h.erro = h.erroDaCarga(args[0]);
  return h.erro ? 1 : 0;
}

function fetchControlado(t, fila, { listagem, shaders = [] }) {
  const esperados = [...shaders], inesperados = [];
  t.after(() => {
    assert.deepEqual(inesperados, [], "requisições inesperadas de shader");
    assert.deepEqual(esperados, [], "requisições de shader esperadas que não ocorreram");
  });
  return function fetch(url) {
    if (url === "/vfx/" && listagem !== undefined) return Promise.resolve(resposta(listagem));
    if (!url.startsWith("/vfx/")) {
      if (url !== esperados[0]) {
        const mensagem = `Requisição inesperada de shader: ${url}`;
        inesperados.push(mensagem);
        throw new Error(mensagem);
      }
      esperados.shift();
    }
    return new Promise((ok) => fila.push({ url, ok }));
  };
}

function harness(t, textoInicial, opcoes = {}) {
  const h = { fila: [], shaders: [], carregados: [], eventSources: 0, erroDaCarga: () => "", erro: "" };
  const elementos = Object.create(null);
  h.ctx = {
    setTimeout, clearTimeout, requestAnimationFrame: (cb) => cb(),
    fetch: fetchControlado(t, h.fila, opcoes),
    document: { getElementById: (id) => (elementos[id] ||= elemento()), querySelectorAll: () => [], addEventListener() {} },
    window: {}, EventSource: class { constructor() { h.eventSources++; } },
    Option: class { constructor(texto, valor) { this.textContent = texto; this.value = valor; } },
    montarPainel() {}, marcarCampo() {}, abrirSecoes() {}, rolarAte() {}, limparTira() {},
    Module: { ccall: (nome, _tipo, _tipos, args) => chamarRuntime(h, nome, args) },
  };
  carregarScripts(h.ctx, ["efeito.js", "timeline.js", "carga_shaders.js", "edicao_viva.js", "historico.js", "fila.js", "abertura.js", "app.js", "app_entrada.js"]);
  h.ctx.montarTimeline = () => {};
  h.ctx.efeito = JSON.parse(textoInicial);
  h.ctx.salvo = canonico(textoInicial);
  h.ctx.ARQUIVO = "a.json";
  return h;
}

module.exports = { carregarScripts, esperar, resposta, harness };
