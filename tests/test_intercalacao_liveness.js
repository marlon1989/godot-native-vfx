const test = require("node:test");
const assert = require("node:assert/strict");
const crypto = require("node:crypto");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const WEB = path.join(__dirname, "..", "web");
const esperar = () => new Promise((r) => setImmediate(r));
const JSON_A = JSON.stringify({ id: "a", duration: 30, seed: 1, layers: [] });

function etagDe(texto) {
  return '"' + crypto.createHash("sha256").update(texto, "utf8").digest("hex") + '"';
}

function respHttp(status, texto, etag) {
  const hdrs = new Map(etag ? [["ETag", etag]] : []);
  return {
    ok: status >= 200 && status < 300,
    status,
    headers: { get: (k) => hdrs.get(k) || null },
    text: async () => texto,
    json: async () => JSON.parse(texto),
  };
}

function criarElemento(winRef) {
  const listeners = {};
  const el = {
    style: {}, options: [], hidden: false, value: "", textContent: "", disabled: false, placeholder: "",
    classList: { add() {}, remove() {} },
    append(o) { this.options.push(o); },
    removeAttribute() {},
    querySelector: () => criarElemento(winRef),
    querySelectorAll: () => [],
    addEventListener(tipo, fn) { (listeners[tipo] ||= []).push(fn); },
    emitir(tipo, ev) { (listeners[tipo] || []).forEach((fn) => fn(ev)); },
  };
  return el;
}

function tratarPutFake(h, arquivo, op) {
  const hdrs = (op && op.headers) || {};
  const body = (op && op.body) || "";
  h.puts.push({ arquivo, headers: { ...hdrs }, body });
  const atual = h.disco.get(arquivo);
  if (hdrs["If-None-Match"] === "*" && atual) return respHttp(412, "");
  if (hdrs["If-Match"] && (!atual || atual.etag !== hdrs["If-Match"])) return respHttp(412, "");
  const novoEtag = etagDe(body);
  h.disco.set(arquivo, { body, etag: novoEtag });
  return respHttp(204, "", novoEtag);
}

function tratarGetFake(h, arquivo) {
  h.gets.push(arquivo);
  const atual = h.disco.get(arquivo);
  if (!atual) return respHttp(404, "");
  return respHttp(200, atual.body, atual.etag);
}

async function esperarPorta(h, nome) {
  if (!h[nome]) return;
  await new Promise((r) => { h[nome + "Res"] = r; });
  h[nome] = false;
  h[nome + "Res"] = null;
}

function soltarPorta(h, nome) {
  const res = h[nome + "Res"];
  assert.equal(typeof res, "function");
  h[nome + "Res"] = null;
  res();
}

function criarFetchFake(h) {
  return async (url, op) => {
    if (url === "/vfx/") return respHttp(200, JSON.stringify([...h.disco.keys()].sort()));
    const arquivo = url.slice("/vfx/".length);
    if (op && op.method === "PUT") {
      await esperarPorta(h, "pausePut");
      if (h.failNextPut) { h.failNextPut = false; throw new Error("falha de rede"); }
      return tratarPutFake(h, arquivo, op);
    }
    await esperarPorta(h, "pauseGet");
    if (h.failNextGet) { h.failNextGet = false; throw new Error("falha de rede"); }
    return tratarGetFake(h, arquivo);
  };
}

function carregarScriptsWeb(ctx) {
  const html = fs.readFileSync(path.join(WEB, "shell.html"), "utf8");
  for (const m of html.matchAll(/<script\s+src="([^"]+)"\s*>\s*<\/script>/g)) {
    vm.runInContext(fs.readFileSync(path.join(WEB, m[1]), "utf8"), ctx, { filename: m[1] });
  }
}

function criarCtx(h, winListeners) {
  return {
    setTimeout, clearTimeout, requestAnimationFrame: (cb) => h.rafQueue.push(cb),
    fetch: criarFetchFake(h),
    confirm: (msg) => { h.confirms.push(msg); return h.nextConfirm; },
    prompt: (msg) => { h.prompts.push(msg); return h.nextPrompt; },
    document: {
      activeElement: { id: "outro", blur() {} },
      getElementById: (id) => (h.elementos[id] ||= criarElemento()),
      querySelectorAll: () => [], addEventListener() {},
    },
    window: { addEventListener: (t, fn) => (winListeners[t] ||= []).push(fn) },
    EventSource: class {}, Option: class { constructor(t, v) { this.textContent = t; this.value = v; } },
    Module: { ccall: (nome) => (nome === "vfx_last_error" ? "" : 0) },
  };
}

function harness() {
  const winListeners = {};
  const h = {
    disco: new Map(), puts: [], gets: [], confirms: [], prompts: [], rafQueue: [],
    elementos: {}, montarPainelCount: 0, nextConfirm: false, nextPrompt: null,
    emitirWindow: (t, e) => (winListeners[t] || []).forEach((fn) => fn(e)),
    flushRaf: () => { const q = h.rafQueue.splice(0); q.forEach((fn) => fn()); },
  };
  h.ctx = criarCtx(h, winListeners);
  vm.createContext(h.ctx);
  carregarScriptsWeb(h.ctx);
  Object.assign(h.ctx, {
    carregarShaders: () => esperarPorta(h, "pauseShader"),
    montarPainel: () => { h.montarPainelCount++; },
    montarTimeline() {}, marcarCampo() {}, abrirSecoes() {}, rolarAte() {},
    limparTira() {}, limparHistorico() {}, atualizarBotoesHistorico() {},
  });
  h.ctx.ligarMonitorCliques();
  return h;
}

function semearDisco(h, nome, obj) {
  const body = JSON.stringify(obj, null, 2) + "\n";
  const etag = etagDe(body);
  h.disco.set(nome, { body, etag });
  return etag;
}

async function dispararConflito412ComGetPausado(h, etag1) {
  h.ctx.efeito.duration = 45;
  h.nextConfirm = true;
  h.pausePut = true;
  const pSalvar = h.ctx.salvar();
  await esperar();
  assert.equal(h.ctx.salvandoEmVoo, 1);
  assert.equal(h.ctx.acoesBloqueadas(), true);
  h.pauseGet = true;
  soltarPorta(h, "pausePut");
  await pSalvar;
  await esperar();
  assert.equal(h.puts[0].headers["If-Match"], etag1);
  assert.equal(JSON.parse(h.disco.get("a.json").body).duration, 75);
  assert.equal(h.confirms.length, 1);
  assert.equal(h.ctx.gravacaoFalhou, true);
  assert.equal(h.ctx.acoesBloqueadas(), true);
  assert.equal(h.ctx.aberturasEmVoo, 1);
}

test("1. Lost update (412) + recuperacao via confirm() -> abrir(ARQUIVO)", async () => {
  const h = harness();
  const etag1 = semearDisco(h, "a.json", JSON.parse(JSON_A));
  await h.ctx.abrir("a.json");
  assert.equal(h.ctx.etagSalvo, etag1);
  assert.equal(h.ctx.acoesBloqueadas(), false);
  const etagExt = semearDisco(h, "a.json", { id: "a", duration: 75, seed: 1, layers: [] });
  await dispararConflito412ComGetPausado(h, etag1);
  soltarPorta(h, "pauseGet");
  await esperar();
  await esperar();
  assert.equal(h.ctx.aberturasEmVoo, 0);
  assert.equal(h.ctx.efeito.duration, 75);
  assert.equal(h.ctx.etagSalvo, etagExt);
  assert.equal(h.ctx.gravacaoFalhou, false);
  assert.equal(h.ctx.acoesBloqueadas(), false);
  h.ctx.efeito.duration = 80;
  await h.ctx.salvar();
  assert.equal(h.puts[1].headers["If-Match"], etagExt);
  assert.equal(JSON.parse(h.disco.get("a.json").body).duration, 80);
  assert.equal(h.ctx.etagSalvo, h.disco.get("a.json").etag);
});

test("2. Arquivo deletado externamente (412 -> 404 no proprio ARQUIVO)", async () => {
  const h = harness();
  const etag1 = semearDisco(h, "a.json", JSON.parse(JSON_A));
  await h.ctx.abrir("a.json");
  assert.equal(h.ctx.etagSalvo, etag1);
  h.disco.delete("a.json");
  h.ctx.efeito.duration = 50;
  await h.ctx.salvar();
  assert.equal(h.puts[0].headers["If-Match"], etag1);
  assert.equal(h.ctx.gravacaoFalhou, true);
  assert.equal(h.ctx.acoesBloqueadas(), true);
  await h.ctx.abrir("a.json");
  assert.equal(h.ctx.etagSalvo, null);
  assert.equal(h.ctx.salvo, "");
  assert.equal(h.ctx.gravacaoFalhou, false);
  assert.equal(h.ctx.acoesBloqueadas(), false);
  assert.equal(h.ctx.ARQUIVO, "a.json");
  assert.ok(h.ctx.document.getElementById("erroTexto").textContent.includes("removido"));
  await h.ctx.salvar();
  assert.equal(h.puts[1].headers["If-None-Match"], "*");
  assert.equal(h.ctx.etagSalvo, h.disco.get("a.json").etag);
  assert.equal(JSON.parse(h.disco.get("a.json").body).duration, 50);
});

test("3. Primeiro salvamento de novo() envia If-None-Match: * e trata colisao 412", async () => {
  const h = harness();
  semearDisco(h, "a.json", JSON.parse(JSON_A));
  await h.ctx.abrir("a.json");
  h.nextPrompt = "novo_ef";
  await h.ctx.novo();
  assert.equal(h.ctx.ARQUIVO, "novo_ef.json");
  assert.equal(h.ctx.salvo, "");
  assert.equal(h.ctx.etagSalvo, null);
  const etagCol = semearDisco(h, "novo_ef.json", { id: "novo_ef", duration: 99, seed: 2, layers: [] });
  await h.ctx.salvar();
  assert.equal(h.puts[0].headers["If-None-Match"], "*");
  assert.equal(h.confirms.length, 0);
  assert.equal(h.disco.get("novo_ef.json").etag, etagCol);
  assert.ok(h.ctx.document.getElementById("erroTexto").textContent.includes("já existe"));
  h.nextPrompt = "livre_ef";
  h.nextConfirm = true;
  await h.ctx.novo();
  assert.equal(h.ctx.ARQUIVO, "livre_ef.json");
  await h.ctx.salvar();
  assert.equal(h.puts[1].headers["If-None-Match"], "*");
  const etagLivre = h.disco.get("livre_ef.json").etag;
  assert.equal(h.ctx.etagSalvo, etagLivre);
  h.ctx.efeito.duration = 40;
  await h.ctx.salvar();
  assert.equal(h.puts[2].headers["If-Match"], etagLivre);
});

test("4. salvar() durante criarVarianteImpacto() em voo nao dispara PUT nem trava", async () => {
  const h = harness();
  semearDisco(h, "a.json", JSON.parse(JSON_A));
  await h.ctx.abrir("a.json");
  h.nextPrompt = "var_a";
  h.pausePut = true;
  const pVar = h.ctx.criarVarianteImpacto();
  await esperar();
  assert.equal(h.ctx.varianteEmVoo, 1);
  assert.equal(h.ctx.acoesBloqueadas(), true);
  await h.ctx.salvar();
  assert.equal(h.puts.length, 0);
  assert.ok(h.ctx.document.getElementById("erroTexto").textContent.includes("aguarde"));
  soltarPorta(h, "pausePut");
  await pVar;
  assert.equal(h.puts.length, 1);
  assert.equal(h.ctx.varianteEmVoo, 0);
  assert.equal(h.ctx.ARQUIVO, "var_a.json");
  assert.equal(h.ctx.acoesBloqueadas(), false);
  h.ctx.efeito.duration = 55;
  await h.ctx.salvar();
  assert.equal(h.puts.length, 2);
  assert.equal(h.puts[1].arquivo, "var_a.json");
});

async function verificarSseComSalvar(h) {
  const getsAntes = h.gets.length;
  h.pausePut = true;
  const pSalva = h.ctx.salvar();
  await esperar();
  assert.equal(h.ctx.salvandoEmVoo, 1);
  await h.ctx.aoMudarEmDisco("a.json");
  assert.equal(h.gets.length, getsAntes);
  soltarPorta(h, "pausePut");
  await pSalva;
  const docAntes = h.ctx.documento;
  const etagReformatado = etagDe(JSON_A);
  h.disco.set("a.json", { body: JSON_A, etag: etagReformatado });
  await h.ctx.aoMudarEmDisco("a.json");
  assert.equal(h.gets.length, getsAntes + 1);
  assert.equal(h.ctx.documento, docAntes);
  assert.equal(h.ctx.etagSalvo, etagReformatado);
  assert.equal(h.ctx.aberturasEmVoo, 0);
}

async function verificarSalvarComVivasEmVoo(h) {
  h.pauseShader = true;
  const pMudar = h.ctx.mudar(() => { h.ctx.efeito.duration = 66; }, true, true);
  await esperar();
  assert.notEqual(h.ctx.vivasEmVoo, null);
  assert.equal(h.ctx.acoesBloqueadas(), true);
  const putsAntes = h.puts.length;
  await h.ctx.salvar();
  assert.equal(h.puts.length, putsAntes);
  assert.ok(h.ctx.document.getElementById("erroTexto").textContent.includes("aguarde"));
  soltarPorta(h, "pauseShader");
  await pMudar;
  assert.equal(h.ctx.vivasEmVoo, null);
  assert.equal(h.ctx.efeito.duration, 66);
}

test("5. Falha de rede, SSE durante salvandoEmVoo, reformatacao canonica e liveness de mudar()", async () => {
  const h = harness();
  semearDisco(h, "a.json", JSON.parse(JSON_A));
  await h.ctx.abrir("a.json");
  h.nextPrompt = "var_net";
  h.failNextPut = true;
  await h.ctx.criarVarianteImpacto();
  assert.equal(h.ctx.varianteEmVoo, 0);
  assert.equal(h.ctx.acoesBloqueadas(), false);
  h.failNextPut = true;
  await h.ctx.salvar();
  assert.equal(h.ctx.salvandoEmVoo, 0);
  assert.equal(h.ctx.gravacaoFalhou, true);
  await h.ctx.abrir("a.json");
  assert.equal(h.ctx.aberturasEmVoo, 0);
  assert.equal(h.ctx.gravacaoFalhou, false);
  await verificarSseComSalvar(h);
  await verificarSalvarComVivasEmVoo(h);
});

function iniciarRemontagemTravada(h, id, foco) {
  h.ctx.document.getElementById("campos").emitir("mousedown", { target: { id } });
  assert.equal(h.ctx.cliqueAtivo, true);
  h.ctx.efeito = { ...h.ctx.efeito };
  h.ctx.remontarPainel({ foco });
  assert.notEqual(h.ctx.remontagemPendente, null);
}

test("6. blur e pointercancel liberam cliqueAtivo; novo mousedown re-enfileira remontagemPendente", async () => {
  const h = harness();
  semearDisco(h, "a.json", JSON.parse(JSON_A));
  await h.ctx.abrir("a.json");
  const baseMontagens = h.montarPainelCount;
  iniciarRemontagemTravada(h, "campo0", 1);
  assert.equal(h.montarPainelCount, baseMontagens);
  h.emitirWindow("blur");
  assert.equal(h.ctx.cliqueAtivo, false);
  h.flushRaf();
  assert.equal(h.ctx.remontagemPendente, null);
  assert.equal(h.montarPainelCount, baseMontagens + 1);
  iniciarRemontagemTravada(h, "campo1", 2);
  h.emitirWindow("pointercancel");
  assert.equal(h.ctx.cliqueAtivo, false);
  h.ctx.document.getElementById("campos").emitir("mousedown", { target: { id: "campo2" } });
  assert.equal(h.ctx.cliqueAtivo, true);
  h.flushRaf();
  assert.notEqual(h.ctx.remontagemPendente, null);
  assert.equal(h.montarPainelCount, baseMontagens + 1);
  await h.ctx.mudar(() => { h.ctx.efeito.duration = 88; }, true, true);
  assert.equal(h.ctx.efeito.duration, 30);
  h.emitirWindow("mouseup");
  h.flushRaf();
  assert.equal(h.ctx.remontagemPendente, null);
  assert.equal(h.montarPainelCount, baseMontagens + 2);
  await h.ctx.mudar(() => { h.ctx.efeito.duration = 77; }, true, true);
  assert.equal(h.ctx.efeito.duration, 77);
});
