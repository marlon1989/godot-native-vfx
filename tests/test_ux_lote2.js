const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const web = path.join(__dirname, "..", "web");
const shell = fs.readFileSync(path.join(web, "shell.html"), "utf8");
const scripts = [...shell.matchAll(/<script src="([^"]+)"><\/script>/g)]
  .map((m) => m[1]).filter((nome) => !nome.startsWith("godot_"));
const copiar = (objeto) => JSON.parse(JSON.stringify(objeto));
const esperar = () => new Promise((ok) => setImmediate(ok));
const gravidade = ["min", "max"].map((lado) => ({
  path: "gravity." + lado, min: -100, max: 100, step: 1, def: 0,
}));
const camada = () => ({ type: "particles", start: 3, end: 30, life: { min: 3, max: 6 } });
const efeito = (id, layers = [camada()]) => ({ id, duration: 60, seed: 1, layers });

class No {
  constructor(tag) {
    this.tagName = tag.toUpperCase();
    this.filhos = [];
    this.dataset = {};
    this.style = {};
    this.classList = { toggle() {}, remove() {}, add() {} };
  }
  set value(v) {
    if (this.type !== "range") { this._v = String(v); return; }
    const lo = Number(this.min ?? 0), hi = Number(this.max ?? 100), n = Math.min(Math.max(Number(v), lo), hi);
    const st = Number(this.step);
    this._v = String(this.step !== "any" && st > 0 ? lo + Math.round((n - lo) / st) * st : n);
  }
  get value() { return this._v ?? ""; }
  set innerHTML(_) { this.filhos = []; }
  get lastChild() { return this.filhos.at(-1); }
  get options() { return this.filhos; }
  append(...filhos) {
    for (const filho of filhos) {
      if (typeof filho === "string") continue;
      filho.parentNode = this;
      this.filhos.push(filho);
    }
  }
  appendChild(filho) { this.append(filho); }
  closest(tag) {
    return this.tagName === tag.toUpperCase() ? this : this.parentNode?.closest(tag);
  }
  setAttribute(nome, valor) { this[nome] = valor; }
  removeAttribute(nome) { delete this[nome]; }
  getContext() { return { fillRect() {} }; }
  setPointerCapture() {}
  getBoundingClientRect() { return { left: 0, top: 0, width: this.width, height: this.height }; }
}

function todos(raiz, predicado) {
  const filhos = raiz.filhos.flatMap((no) => todos(no, predicado));
  return predicado(raiz) ? [raiz, ...filhos] : filhos;
}

function carregarRuntime(h, texto) {
  const obj = JSON.parse(texto);
  h.loads.push(obj);
  const invalida = obj.layers.findIndex((c) => !Number.isInteger(c.start) || c.start < 0 || c.start > 1e6 ||
    (c.end !== undefined ? c.start >= c.end : c.start + (c.life?.max || 0) > 1e6));
  if (invalida >= 0) h.erro = "layers[" + invalida + "].start inválido";
  else if (obj.id === h.recusarId) h.erro = "efeito recusado";
  else { h.runtime = obj; h.erro = ""; }
  return h.erro ? 1 : 0;
}

function ajustarRuntime(h, args) {
  const [i, caminho, v] = args, lado = caminho.split(".")[1];
  const c = h.runtime.layers[i], anterior = c.gravity || { min: 0, max: 0 };
  const proposta = { ...anterior, [lado]: v };
  h.parametros.push([caminho, v]);
  if (proposta.min > proposta.max || h.parametros.length === h.recusarChamada) {
    h.erro = 'set_param(' + i + ', "' + caminho + '"): faixa recusada';
  } else { c.gravity = proposta; h.erro = ""; }
}

function fetchFalso(h, url, opcoes) {
  if (opcoes?.method === "PUT") {
    h.salvamentos.push([url, JSON.parse(opcoes.body)]);
    return { ok: true };
  }
  if (url === "/vfx/") return { ok: true, json: async () => Object.keys(h.disco) };
  assert.ok(url.startsWith("/vfx/") && h.disco[url.slice(5)], url);
  return { ok: true, text: async () => JSON.stringify(h.disco[url.slice(5)]) };
}

function contexto(h) {
  return {
    document: {
      getElementById: (id) => h.nos[id] || null,
      createElement: (tag) => new No(tag), querySelectorAll: () => [], addEventListener() {},
    },
    window: {}, EventSource: class {},
    Option: class extends No {
      constructor(t, v) { super("option"); this.textContent = t; this.value = v; }
    },
    fetch: async (url, opcoes) => fetchFalso(h, url, opcoes),
    requestAnimationFrame: (cb) => cb(), setTimeout: () => 1, clearTimeout() {},
    prompt: () => { h.perguntas++; return h.resposta; }, confirm: () => true,
    GodotImport: { importarTscn: (_, id) => efeito(id) },
    Module: { FS: { readFile: () => "" }, ccall(nome, _retorno, _tipos, args) {
      if (nome === "vfx_schema_json") return JSON.stringify({ particles: gravidade });
      if (nome === "vfx_last_error") return h.erro;
      if (nome === "vfx_load_json") return carregarRuntime(h, args[0]);
      if (nome === "vfx_set_param") return ajustarRuntime(h, args);
      throw new Error(nome);
    } },
  };
}

function editor(objeto = efeito("atual")) {
  const nos = Object.fromEntries([...shell.matchAll(/<(\w+)[^>]*\bid="([^"]+)"[^>]*>/g)]
    .map(([html, tag, id]) => [id, Object.assign(new No(tag), { disabled: /\bdisabled\b/.test(html) })]));
  const h = { nos, disco: { "atual.json": copiar(objeto), "aoe.json": efeito("aoe") },
    loads: [], parametros: [], salvamentos: [], perguntas: 0, resposta: "aoe_copia", erro: "" };
  const ctx = h.ctx = vm.createContext(contexto(h));
  for (const f of scripts) vm.runInContext(fs.readFileSync(path.join(web, f), "utf8"), ctx, { filename: f });
  ctx.efeito = copiar(objeto);
  ctx.ARQUIVO = "atual.json";
  ctx.salvo = ctx.serializar(objeto);
  h.runtime = copiar(objeto);
  ctx.remontarPainel();
  ctx.ligarControles();
  return h;
}

const botao = (raiz, texto) => todos(raiz, (el) => el.tagName === "BUTTON" && el.textContent === texto)[0];
const barra = (h) => todos(h.nos.timeline, (el) => el.className?.startsWith("barra "))[0];
const campo = (h, nome) => todos(h.nos.campos, (el) => el.dataset.campo === nome)[0]?.lastChild;
const editar = (no, v) => { no.value = String(v); return (no.onchange || no.oninput)(); };
const controles = (h) => [
  ...todos(h.nos.campos, (el) => el.type === "range" && el.dataset.focoCampo?.startsWith("gravity.")),
  campo(h, "gravity.min"), campo(h, "gravity.max"),
];

function conferirFaixa(h, min, max) {
  assert.deepEqual(controles(h).map((el) => Number(el.value)), [min, max, min, max], "os quatro controles");
  assert.deepEqual(h.runtime.layers[0].gravity, { min, max });
  const valido = h.ctx.efeito.layers[0].gravity || { min: 0, max: 0 };
  assert.deepEqual(copiar(valido), { min, max });
}

const cruzamentos = [
  { lado: "min", valor: 10, amplitude: 10, ordem: ["gravity.max", "gravity.min"], indices: [0, 2] },
  { lado: "max", valor: -10, amplitude: -10, ordem: ["gravity.min", "gravity.max"], indices: [1, 3] },
];

for (const { lado, valor, amplitude, ordem, indices } of cruzamentos) {
  test("Lote 2: cruzar " + lado + " sincroniza quatro controles em uma edição viva", () => {
    for (const i of indices) {
      const h = editor();
      editar(controles(h)[i], valor);
      assert.deepEqual(h.parametros, ordem.map((p) => [p, valor]), "o extremo que alarga vai primeiro");
      conferirFaixa(h, amplitude, amplitude);
      h.ctx.fecharEdicaoViva();
      assert.equal(h.ctx.historico.desfazer.length, 1);
      assert.equal(Object.hasOwn(JSON.parse(h.ctx.historico.desfazer[0]).layers[0], "gravity"), false);
    }
  });

  test("Lote 2: rollback ao cruzar " + lado + " se a segunda chamada falhar", () => {
    for (const i of indices) {
      const h = editor();
      h.recusarChamada = 2;
      editar(controles(h)[i], valor);
      assert.deepEqual(h.parametros, [[ordem[0], valor], [ordem[1], valor], [ordem[0], 0]]);
      conferirFaixa(h, 0, 0);
      assert.equal(Object.hasOwn(h.ctx.efeito.layers[0], "gravity"), false);
      assert.match(h.ctx.ultimoErro, /faixa recusada/);
      h.ctx.fecharEdicaoViva();
      assert.equal(h.ctx.historico.desfazer.length, 0);
    }
  });
}

test("Lote 2: start muda a barra e o painel restaura o último valor aceito", async () => {
  const h = editor(), entrada = campo(h, "start");
  assert.equal(entrada.type, "number");
  assert.deepEqual([+entrada.min, +entrada.max, +entrada.step], [0, 1e6, 1]);
  await editar(entrada, 12);
  await h.ctx.filaDeEdicoes;
  assert.equal(h.ctx.efeito.layers[0].start, 12);
  assert.equal(barra(h).style.left, "20%");
  for (const invalido of [30, 1000001, 12.5, -1]) {
    await editar(campo(h, "start"), invalido);
    await h.ctx.filaDeEdicoes;
    assert.equal(+campo(h, "start").value, 12);
    assert.equal(barra(h).style.left, "20%");
    assert.equal(h.runtime.layers[0].start, 12);
    assert.match(h.ctx.ultimoErro, /start inválido/);
  }
  assert.equal(h.ctx.historico.desfazer.length, 1);
});

test("Lote 2: start sem end respeita o limite de start + life", async () => {
  const c = camada();
  delete c.end;
  const h = editor(efeito("atual", [c]));
  editar(campo(h, "start"), 1e6);
  await h.ctx.filaDeEdicoes;
  assert.equal(+campo(h, "start").value, 3);
  assert.equal(barra(h).style.left, "5%");
  assert.match(h.ctx.ultimoErro, /start inválido/);
});

test("Lote 2: nome editado aparece no resumo, rótulo e barra, e vazio omite a chave", async () => {
  const h = editor();
  editar(campo(h, "name"), "  Impacto  ");
  await h.ctx.filaDeEdicoes;
  assert.equal(h.ctx.efeito.layers[0].name, "Impacto");
  assert.equal(todos(h.nos.campos, (el) => el.tagName === "SUMMARY")[0].textContent, "0 · Impacto");
  assert.equal(barra(h).textContent, "0 · Impacto");
  assert.equal(barra(h).parentNode.parentNode.filhos[0].textContent, "0 · Impacto");
  editar(campo(h, "name"), "  ");
  await h.ctx.filaDeEdicoes;
  assert.equal(Object.hasOwn(h.ctx.efeito.layers[0], "name"), false);
  assert.equal(barra(h).textContent, "0 · particles");
});

test("Lote 2: alfa numérico e slider sincronizam e remoção preserva pelo menos uma parada", () => {
  const h = editor(), mudancas = [];
  const grad = h.ctx.montarGradiente([[0, "#ffffff80"], [1, "#00000020"]], (p) => mudancas.push(copiar(p)));
  const [cv, , slider, numero, remover] = grad.filhos;
  assert.equal(numero.type, "number");
  assert.deepEqual([+numero.min, +numero.max, +numero.step], [0, 255, 1]);
  assert.equal(+numero.value, 128);
  editar(numero, 48);
  assert.equal(+slider.value, 48);
  assert.equal(mudancas.at(-1)[0][1], "#ffffff30");
  editar(slider, 64);
  assert.equal(+numero.value, 64);
  assert.equal(mudancas.at(-1)[0][1], "#ffffff40");
  assert.equal(remover.textContent, "remover parada");
  assert.equal(remover.disabled, false);
  remover.onclick();
  assert.deepEqual(mudancas.at(-1), [[1, "#00000020"]]);
  assert.equal(+numero.value, 32);
  assert.equal(+slider.value, 32);
  assert.equal(remover.disabled, true);
  remover.onclick();
  cv.oncontextmenu({ clientX: 240, clientY: 23, preventDefault() {} });
  assert.equal(mudancas.length, 3);
});

function botoes(h, desfazer, refazer) {
  assert.ok(h.nos.desfazer && h.nos.refazer, "botões no shell");
  assert.deepEqual([h.nos.desfazer.disabled, h.nos.refazer.disabled], [desfazer, refazer]);
}

test("Lote 2: botões de histórico acompanham editar, desfazer, refazer, viva e troca", async () => {
  const h = editor();
  botoes(h, true, true);
  await h.ctx.editar(() => { h.ctx.efeito.seed = 2; });
  botoes(h, false, true);
  await h.nos.desfazer.onclick();
  assert.equal(h.ctx.efeito.seed, 1);
  botoes(h, true, false);
  await h.nos.refazer.onclick();
  assert.equal(h.ctx.efeito.seed, 2);
  botoes(h, false, true);
  await h.ctx.abrir("aoe.json");
  botoes(h, true, true);
  editar(controles(h)[0], 4);
  botoes(h, false, true);
  h.ctx.fecharNaFila();
  await h.ctx.filaDeEdicoes;
  botoes(h, false, true);
  await h.nos.desfazer.onclick();
  botoes(h, true, false);
  editar(controles(h)[0], 3);
  botoes(h, false, true);
  await h.ctx.abrir("atual.json");
  botoes(h, true, true);
});

test("Lote 2: botão da timeline duplica logo após a origem e faz cópia independente", async () => {
  const h = editor(efeito("atual", [camada(), { ...camada(), name: "seguinte" }]));
  botao(h.nos.timeline, "⎘").onclick();
  await h.ctx.filaDeEdicoes;
  const [a, b, seguinte] = h.ctx.efeito.layers;
  assert.deepEqual(copiar(a), copiar(b));
  assert.equal(seguinte.name, "seguinte");
  b.life.max = 7;
  assert.equal(a.life.max, 6);
  assert.equal(h.ctx.historico.desfazer.length, 1);
});

const importar = (h) => h.ctx.importarGodot("/sprites/demo/Prefabs/AoE.tscn");

test("Lote 2: reimportar em colisão salva no destino novo com id novo", async () => {
  const h = editor();
  h.nos.tira.src = "tira.png";
  await importar(h);
  assert.equal(h.perguntas, 1);
  assert.equal(h.ctx.efeito.id, "aoe_copia");
  assert.equal(h.loads[0].id, "aoe_copia");
  assert.equal(h.ctx.ARQUIVO, "aoe_copia.json");
  assert.equal(h.nos.tira.src, undefined);
  await h.ctx.salvar();
  assert.deepEqual(h.salvamentos.map(([url, obj]) => [url, obj.id]), [["/vfx/aoe_copia.json", "aoe_copia"]]);
});

test("Lote 2: cancelar ou informar nome inválido ou já existente preserva o documento e a tira", async () => {
  for (const resposta of [null, "atual", "Nome inválido"]) {
    const h = editor();
    h.resposta = resposta;
    h.nos.tira.src = "tira.png";
    const anterior = h.ctx.efeito, geracao = h.ctx.geracao;
    await importar(h);
    assert.equal(h.perguntas, 1);
    assert.equal(h.ctx.efeito, anterior);
    assert.equal(h.ctx.geracao, geracao);
    assert.equal(h.ctx.ARQUIVO, "atual.json");
    assert.equal(h.nos.tira.src, "tira.png");
    assert.deepEqual(h.loads, []);
    if (resposta !== null) assert.match(h.ctx.ultimoErro, /nome inválido|já existe/);
  }
});

test("Lote 2: runtime recusando reimportação preserva documento, tira e destino anterior", async () => {
  const h = editor();
  h.recusarId = "aoe_copia";
  h.nos.tira.src = "tira.png";
  const anterior = copiar(h.ctx.efeito), salvo = h.ctx.salvo, documento = h.ctx.documento;
  await importar(h);
  assert.equal(h.loads[0]?.id, "aoe_copia");
  assert.match(h.ctx.ultimoErro, /efeito recusado/);
  assert.deepEqual(copiar(h.ctx.efeito), anterior);
  assert.equal(h.ctx.salvo, salvo);
  assert.equal(h.ctx.documento, documento);
  assert.equal(h.ctx.ARQUIVO, "atual.json");
  assert.equal(h.nos.tira.src, "tira.png");
});

async function adiarImportacao(h) {
  let liberar;
  const original = h.ctx.aplicarTroca;
  h.ctx.aplicarTroca = () => original().then((ok) => new Promise((r) => { liberar = () => r(ok); }));
  const importacao = importar(h);
  await esperar();
  assert.equal(typeof liberar, "function");
  assert.equal(h.ctx.ARQUIVO, "atual.json");
  h.ctx.aplicarTroca = original;
  return { importacao, liberar };
}

test("Lote 2: abertura concorrente vence o import e define o destino de Salvar", async () => {
  const h = editor();
  const { importacao, liberar } = await adiarImportacao(h);
  await h.ctx.abrir("aoe.json");
  liberar();
  await importacao;
  assert.equal(h.ctx.efeito.id, "aoe");
  assert.equal(h.ctx.ARQUIVO, "aoe.json");
  await h.ctx.salvar();
  assert.deepEqual(h.salvamentos.map(([url, obj]) => [url, obj.id]), [["/vfx/aoe.json", "aoe"]]);
});

test("Lote 2: cruzar fora da escala inicial ajusta limites dos sliders reais", () => {
  const h = editor();
  editar(controles(h)[2], 2000);
  conferirFaixa(h, 2000, 2000);
  assert.equal(controles(h)[0].max, 2000);
  assert.equal(controles(h)[1].max, 2000);
});

test("Lote 2: abertura concorrente recusada restaura o documento anterior ao import", async () => {
  const h = editor();
  editar(controles(h)[2], 10);
  h.recusarId = "aoe";
  h.nos.tira.src = "tira.png";
  const { importacao, liberar } = await adiarImportacao(h);
  await h.ctx.abrir("aoe.json");
  liberar();
  await importacao;
  assert.equal(h.ctx.efeito.id, "atual");
  assert.equal(h.runtime.id, "atual");
  assert.equal(h.ctx.ARQUIVO, "atual.json");
  assert.equal(h.nos.tira.src, "tira.png");
  assert.equal(h.nos.desfazer.disabled, false);
  await h.nos.desfazer.onclick();
  assert.equal(Object.hasOwn(h.ctx.efeito.layers[0], "gravity"), false);
});

test("Lote 2: desfazer recusado sobre importação em voo restaura o documento confirmado", async () => {
  const h = editor();
  h.ctx.editar(() => { h.ctx.efeito.duration = 90; });
  await h.ctx.filaDeEdicoes;
  const { importacao, liberar } = await adiarImportacao(h);
  h.recusarId = "atual";
  await h.nos.desfazer.onclick();
  liberar();
  await importacao;
  assert.equal(h.ctx.efeito.id, "atual");
  assert.equal(h.ctx.efeito.duration, 90);
  assert.equal(h.ctx.ARQUIVO, "atual.json");
  await h.ctx.salvar();
  assert.deepEqual(h.salvamentos.map(([url, obj]) => [url, obj.duration, obj.id]), [["/vfx/atual.json", 90, "atual"]]);
});

test("Lote 2: duas reimportações concorrentes preservam sempre a segunda escolha", async () => {
  for (const ordem of [[0, 1], [1, 0]]) {
    const h = editor(), respostas = [];
    h.ctx.listarEfeitos = () => (respostas.length < 2 ? new Promise((ok) => respostas.push(ok)) : Promise.resolve(["atual.json"]));
    const p1 = h.ctx.importarGodot("/primeira.tscn"), p2 = h.ctx.importarGodot("/segunda.tscn");
    respostas[ordem[0]](["atual.json"]);
    await esperar();
    respostas[ordem[1]](["atual.json"]);
    await Promise.all([p1, p2]);
    assert.equal(h.ctx.efeito.id, "segunda");
    assert.equal(h.ctx.ARQUIVO, "segunda.json");
  }
});
