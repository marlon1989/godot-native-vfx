"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const WEB = path.join(__dirname, "..", "web");

function filhoDe(no) {
  return typeof no === "string" ? { textContent: no, dataset: {}, contains: () => false, querySelectorAll: () => [] } : no;
}

function noDom(documento, tagName) {
  const classes = new Set(), eventos = new Map();
  classes.remove = classes.delete;
  return {
    tagName, children: [], dataset: {}, style: {}, options: [], classList: classes,
    append(...nos) { for (const no of nos) this.appendChild(no); },
    appendChild(no) { const f = filhoDe(no); this.children.push(f); f.parent = this; },
    contains(no) { return !!no && (no === this || this.children.some((filho) => filho.contains(no))); },
    closest(seletor) { return corresponde(this, seletor) ? this : this.parent?.closest(seletor); },
    querySelectorAll(seletor) { return this.children.flatMap((no) => buscar(no, seletor)); },
    focus() { documento.activeElement = this; },
    removeAttribute(nome) { delete this[nome]; },
    addEventListener(tipo, acao, opcoes) { eventos.set(tipo, { acao, opcoes }); },
    removeEventListener(tipo) { eventos.delete(tipo); },
    dispatchEvent(evento) {
      this["on" + evento.type]?.(evento);
      const ouvinte = eventos.get(evento.type);
      if (ouvinte?.opcoes?.once) eventos.delete(evento.type);
      ouvinte?.acao.call(this, evento);
    },
    set innerHTML(_) {
      if (this.contains(documento.activeElement)) documento.activeElement = null;
      this.children = [];
    },
    set textContent(texto) { this.innerHTML = ""; this.texto = texto; },
    get textContent() { return this.texto ?? this.children.map((no) => no.textContent).join(""); },
  };
}

function corresponde(no, seletor) {
  if (seletor === "[data-campo]") return !!no.dataset && "campo" in no.dataset;
  if (seletor === "[data-foco-campo]") return !!no.dataset && "focoCampo" in no.dataset;
  if (seletor === ".erro-campo") return !!no.classList && no.classList.has("erro-campo");
  return seletor.split(",").some((s) => {
    const t = s.trim();
    return t.startsWith("#") ? no.id === t.slice(1) : no.tagName === t.toUpperCase();
  });
}

function buscar(no, seletor) {
  return [...(corresponde(no, seletor) ? [no] : []), ...no.querySelectorAll(seletor)];
}

function montarDOM() {
  const nos = {}, documento = {
    createElement: (tag) => noDom(documento, tag.toUpperCase()),
    getElementById: (id) => (nos[id] ||= Object.assign(documento.createElement("div"), { id })),
    querySelectorAll: (seletor) => nos.campos.querySelectorAll(seletor.replace(/^#campos /, "")),
    addEventListener() {},
  };
  nos.erro = Object.assign(documento.createElement("div"), { id: "erro" });
  nos.erro.append(documento.getElementById("erroTexto"), documento.getElementById("fecharErro"));
  return { nos, documento };
}

function runtime(h, nome, valores) {
  if (nome === "vfx_schema_json") return h.schema || "{}";
  if (nome === "vfx_last_error") return h.erro;
  assert.equal(nome, "vfx_load_json");
  h.erro = h.recusa(JSON.parse(valores[0]));
  return h.erro ? 1 : 0;
}

function editor(opcoes = {}) {
  const { nos, documento } = montarDOM();
  const h = { nos, erro: "", recusa: () => "", schema: opcoes.schema };
  h.ctx = vm.createContext({
    document: documento, window: {}, EventSource: class {}, Event,
    Option: function () { return documento.createElement("option"); },
    confirm: () => true, prompt: () => "novo",
    URL: { revokeObjectURL() {}, createObjectURL: () => "blob:x" },
    Module: { ccall: (nome, _tipo, _args, valores) => runtime(h, nome, valores), FS: { readFile: () => "" } },
    elemento: (tag) => documento.createElement(tag), montarTimeline() {}, selecaoValida: (i) => i,
    carregarShaders: async () => {}, fecharEdicaoViva() {}, antesDaEdicaoViva() {}, pendente: null,
  });
  const { ctx } = h;
  for (const file of ["efeito.js", "fila.js", "abertura.js", "app.js", "app_entrada.js", "faixa.js", "painel.js", "painel_uniforms.js"]) {
    vm.runInContext(fs.readFileSync(path.join(WEB, file), "utf8"), ctx, { filename: file });
  }
  Object.assign(ctx, {
    efeito: { ...ctx.novoEfeito("anterior"), layers: [{ type: "screen" }] },
    ARQUIVO: "anterior.json", historico: ctx.novoHistorico(), doisQuadros: async () => {},
    listarEfeitos: async () => [], limparHistorico() {},
    GodotImport: { importarTscn: () => ({ ...ctx.novoEfeito("importado"), seed: 7 }) },
  });
  ctx.salvo = ctx.serializar(ctx.efeito);
  ctx.ligarControles();
  ctx.remontarPainel();
  return h;
}

function rotulo(h, nome) {
  return h.nos.campos.querySelectorAll("[data-campo]").find((no) => no.dataset.campo === nome);
}

function numero(h, nome) {
  return rotulo(h, nome).querySelectorAll("input")[0];
}

test("rollback de Novo e de edição preserva erro bruto, marcação e botão de fechar", async () => {
  const h = editor();
  const { ctx, nos } = h;
  const recusaNovo = 'linha 4: campo "duration" ausente ou inválido';
  h.recusa = (obj) => obj.id === "novo" ? recusaNovo : "";
  await ctx.novo();
  assert.equal(ctx.efeito.id, "anterior");
  assert.ok(nos.erro.contains(nos.fecharErro));
  assert.equal(ctx.ultimoErro, recusaNovo);
  assert.equal(nos.erroTexto.textContent, 'campo "duration" ausente ou inválido');
  assert.equal(rotulo(h, "duration").title, nos.erroTexto.textContent);
  const recusaEdicao = 'set_param(0, "end"): valor fora da faixa';
  h.recusa = (obj) => obj.duration === 0 ? recusaEdicao : "";
  await ctx.editar(() => { ctx.efeito.duration = 0; });
  assert.equal(ctx.efeito.duration, 60);
  assert.equal(ctx.ultimoErro, recusaEdicao);
  assert.equal(nos.erroTexto.textContent, "valor fora da faixa");
  assert.ok(rotulo(h, "end").classList.has("erro-campo"));
  assert.equal(rotulo(h, "end").title, "valor fora da faixa");
  ctx.mostrar('linha 8: set_uniform(0, "end"): valor incompatível');
  assert.equal(rotulo(h, "end").title, "valor incompatível");
  assert.ok(nos.erro.contains(nos.fecharErro));
  nos.fecharErro.onclick();
  assert.equal(ctx.ultimoErro, "");
  assert.equal(nos.erroTexto.textContent, "");
  assert.equal(nos.erro.style.display, "none");
  assert.equal(nos.campos.querySelectorAll(".erro-campo").length, 0);
  assert.equal(rotulo(h, "end").title, undefined);
  assert.ok(nos.erro.contains(nos.fecharErro));
});

function shaderControlado(ctx) {
  let liberarShader, entrou;
  const entrouNoShader = new Promise((resolve) => { entrou = resolve; });
  const shader = new Promise((resolve) => { liberarShader = resolve; });
  ctx.carregarShaders = () => { entrou(); return shader; };
  return { entrouNoShader, liberarShader };
}

test("Tab de duration para seed preserva foco e valor digitado durante a carga", async () => {
  const h = editor();
  const { ctx } = h;
  const { entrouNoShader, liberarShader } = shaderControlado(ctx);
  const duration = numero(h, "duration"), seed = numero(h, "seed");
  duration.focus();
  duration.value = "90";
  duration.dispatchEvent(new Event("change"));
  await entrouNoShader;
  seed.focus();
  seed.value = "123";
  liberarShader();
  await ctx.filaDeEdicoes;
  const refeito = numero(h, "seed");
  assert.equal(ctx.document.activeElement, refeito);
  assert.notEqual(refeito, seed);
  assert.equal(refeito.value, "123");
  assert.equal(ctx.efeito.seed, 1, "remontagem não confirma a edição pendente");
  refeito.dispatchEvent(new Event("change"));
  refeito.dispatchEvent(new Event("blur"));
  await ctx.filaDeEdicoes;
  assert.equal(ctx.efeito.seed, 123);
  refeito.focus();
  refeito.value = "321";
  await ctx.editar(() => { ctx.efeito.duration = 100; });
  numero(h, "seed").dispatchEvent(new Event("blur"));
  await ctx.filaDeEdicoes;
  assert.equal(ctx.efeito.seed, 321, "sair do campo confirma o texto restaurado mesmo sem change nativo");
});

test("remontagem intra-documento preserva foco em slider de faixa min/max", () => {
  const schema = JSON.stringify({
    particles: [
      { path: "speed.min", min: 0, max: 600, step: 1, def: 0 },
      { path: "speed.max", min: 0, max: 600, step: 1, def: 0 },
    ],
  });
  const h = editor({ schema });
  const { ctx, nos } = h;
  ctx.efeito = {
    ...ctx.novoEfeito("p"),
    layers: [{ type: "particles", life: { min: 10, max: 20 }, speed: { min: 10, max: 50 } }],
  };
  ctx.remontarPainel();
  const sliderMax = nos.campos.querySelectorAll("[data-foco-campo]").find((el) => el.dataset.focoCampo === "speed.max");
  assert.ok(sliderMax);
  sliderMax.focus();
  ctx.remontarPainel({ preservarFoco: true });
  const novoSliderMax = nos.campos.querySelectorAll("[data-foco-campo]").find((el) => el.dataset.focoCampo === "speed.max");
  assert.notEqual(novoSliderMax, sliderMax);
  assert.equal(ctx.document.activeElement, novoSliderMax);
});

test("novo e importarGodot superados durante listarEfeitos preservam abertura mais recente e tira", async () => {
  const h = editor();
  const { ctx, nos } = h;
  ctx.document.getElementById("tira").src = "blob:vencedora";
  let liberarListagem;
  ctx.listarEfeitos = () => new Promise((resolve) => { liberarListagem = resolve; });
  const emNovo = ctx.novo();
  ctx.geracao++;
  liberarListagem(["novo.json", "importado.json"]);
  await emNovo;
  assert.equal(ctx.efeito.id, "anterior");
  assert.equal(nos.tira.src, "blob:vencedora");
  assert.equal(nos.erroTexto.textContent, "");

  const emImport = ctx.importarGodot("/importado.tscn");
  ctx.geracao++;
  liberarListagem(["novo.json", "importado.json"]);
  await emImport;
  assert.equal(ctx.efeito.id, "anterior");
  assert.equal(nos.tira.src, "blob:vencedora");
  assert.equal(nos.erroTexto.textContent, "");
});

test("importação não leva foco nem seed pendente do efeito anterior", async () => {
  const h = editor();
  const seed = numero(h, "seed");
  seed.focus();
  seed.value = "123";
  await h.ctx.importarGodot("/importado.tscn");
  assert.equal(h.ctx.efeito.id, "importado");
  assert.equal(h.ctx.efeito.seed, 7);
  assert.equal(String(numero(h, "seed").value), "7");
  assert.notEqual(h.ctx.document.activeElement, numero(h, "seed"));
});

test("isolarTeclasDoCanvas bloqueia captura de teclas da UI mas preserva canvas", () => {
  const { nos, documento } = montarDOM();
  documento.getElementById("painel").append(documento.getElementById("campos"));
  const input = documento.createElement("input");
  nos.campos.append(input);
  const canvas = Object.assign(documento.createElement("canvas"), { id: "canvas" });
  const ouvintes = {};
  const win = { addEventListener: (t, fn, cap) => { ouvintes[t] = { fn, cap }; } };
  const h = editor();
  h.ctx.isolarTeclasDoCanvas(win);
  let recebidos = 0;
  win.addEventListener("keydown", () => { recebidos++; }, true);
  ouvintes.keydown.fn({ target: input, key: "Tab" });
  assert.equal(recebidos, 0);
  ouvintes.keydown.fn({ target: canvas, key: "t" });
  assert.equal(recebidos, 1);
});

test("remontarPainel adia reconstrução durante clique em #campos até mouseup", async () => {
  const winOuvintes = new Map();
  const h = editor();
  const { ctx, nos } = h;
  winOuvintes.set("mouseup", []);
  nos.painel.append(nos.campos);
  ctx.window.addEventListener = (t, fn) => {
    winOuvintes.set(t, (winOuvintes.get(t) || []).concat(fn));
  };
  ctx.ligarControles();
  const dur = numero(h, "duration");
  dur.focus();
  const outro = nos.campos.querySelectorAll("summary")[0] || ctx.document.createElement("summary");
  nos.campos.dispatchEvent({ type: "mousedown", target: outro });
  await ctx.editar(() => { ctx.efeito.duration = 105; });
  assert.equal(numero(h, "duration"), dur);
  ctx.selecionada = 0;
  winOuvintes.get("mouseup").forEach((fn) => fn());
  await new Promise((r) => setTimeout(r, 20));
  assert.notEqual(numero(h, "duration"), dur);
  assert.equal(ctx.selecionada, 0);
});

test("Tab adia remontagem até o navegador concluir o foco no próximo campo", async () => {
  const h = editor();
  const { ctx, nos } = h;
  ctx.setTimeout = setTimeout;
  ctx.ligarControles();
  const dur = numero(h, "duration"), seedAntes = numero(h, "seed");
  dur.focus();
  nos.campos.dispatchEvent({ type: "keydown", key: "Tab" });
  dur.value = "105";
  dur.onchange();
  await ctx.filaDeEdicoes;
  assert.equal(numero(h, "seed"), seedAntes);
  seedAntes.focus();
  await new Promise((r) => setTimeout(r, 20));
  const seedDepois = numero(h, "seed");
  assert.notEqual(seedDepois, seedAntes);
  assert.equal(ctx.document.activeElement, seedDepois);
});
