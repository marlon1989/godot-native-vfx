const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const WEB = path.join(__dirname, "..", "web");
const JSON_A = JSON.stringify({ id: "a", duration: 30, seed: 1, layers: [] });
const JSON_B = JSON.stringify({ id: "b", duration: 40, seed: 2, layers: [] });
const AVISO_PP = "post_process degradado: FBO R16G16B16A16 incompleto";
const AVISO_GLOW = "glow degradado: FBO R16G16B16A16 incompleto";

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

function criarElemento(id) {
  const botoes = () => [{}, {}];
  return {
    id,
    style: {},
    dataset: {},
    options: [],
    hidden: false,
    value: "",
    textContent: "",
    disabled: false,
    placeholder: "",
    classList: { add() {}, remove() {} },
    append(o) { this.options.push(o); },
    removeAttribute() {},
    querySelector: () => criarElemento(id + "_sub"),
    querySelectorAll: (sel) => (sel === "button" && /^comparacao\d+$/.test(id) ? botoes() : []),
    addEventListener() {},
  };
}

function carregarScriptsWeb(ctx) {
  const html = fs.readFileSync(path.join(WEB, "shell.html"), "utf8");
  for (const m of html.matchAll(/<script\s+src="([^"]+)"\s*>\s*<\/script>/g)) {
    vm.runInContext(fs.readFileSync(path.join(WEB, m[1]), "utf8"), ctx, { filename: m[1] });
  }
}

function criarFetchFake(h) {
  return async (url, op) => {
    if (url === "/vfx/") return respHttp(200, JSON.stringify([...h.disco.keys()].sort()));
    const arquivo = url.slice("/vfx/".length);
    if (op && op.method === "PUT") {
      if (h.nextPutStatus !== 204) return respHttp(h.nextPutStatus, "");
      h.disco.set(arquivo, { body: op.body || "", etag: '"e1"' });
      return respHttp(204, "", '"e1"');
    }
    const atual = h.disco.get(arquivo);
    return atual ? respHttp(200, atual.body, atual.etag) : respHttp(404, "");
  };
}

function criarCtx(h) {
  return {
    setTimeout,
    clearTimeout,
    requestAnimationFrame: (cb) => h.rafQueue.push(cb),
    fetch: criarFetchFake(h),
    confirm: () => true,
    prompt: () => null,
    document: {
      activeElement: { id: "outro", blur() {} },
      getElementById: (id) => (h.elementos[id] ||= criarElemento(id)),
      querySelectorAll: () => [],
      addEventListener() {},
    },
    window: { addEventListener() {} },
    EventSource: class {},
    Option: class { constructor(t, v) { this.textContent = t; this.value = v; } },
    Module: {
      ccall(nome) {
        if (nome === "vfx_last_error") return h.runtimeMsg;
        if (nome === "vfx_frame") return h.frame;
        return 0;
      },
    },
  };
}

function stubsUi() {
  return {
    carregarShaders: async () => {},
    montarPainel() {},
    montarTimeline() {},
    marcarCampo() {},
    abrirSecoes() {},
    rolarAte() {},
    limparTira() {},
    limparHistorico() {},
    atualizarBotoesHistorico() {},
  };
}

function harness() {
  const h = {
    disco: new Map([["a.json", { body: JSON_A, etag: '"ea"' }], ["b.json", { body: JSON_B, etag: '"eb"' }]]),
    elementos: { erro: Object.assign(criarElemento("erro"), { style: { display: "none" } }) },
    rafQueue: [],
    runtimeMsg: "",
    frame: 0,
    nextPutStatus: 204,
    tickRaf() {
      const batch = h.rafQueue.splice(0);
      assert.ok(batch.length > 0, "rafQueue deve ter callback agendado");
      batch.forEach((fn) => fn());
    },
  };
  h.ctx = criarCtx(h);
  vm.createContext(h.ctx);
  carregarScriptsWeb(h.ctx);
  Object.assign(h.ctx, stubsUi());
  h.ctx.ligarControles();
  h.ctx.acompanharQuadro();
  return h;
}

function banner(h) {
  return {
    display: h.ctx.document.getElementById("erro").style.display,
    texto: h.ctx.document.getElementById("erroTexto").textContent,
  };
}

test("1. Aviso tardio pos-renderizacao aparece no proximo tick de acompanharQuadro()", async () => {
  const h = harness();
  await h.ctx.abrir("a.json");
  assert.deepEqual(banner(h), { display: "none", texto: "" });
  assert.equal(h.ctx.erroAtualEhRuntime, false);
  h.runtimeMsg = AVISO_PP;
  h.tickRaf();
  assert.deepEqual(banner(h), { display: "block", texto: AVISO_PP });
  assert.equal(h.ctx.erroAtualEhRuntime, true);
  h.tickRaf();
  assert.deepEqual(banner(h), { display: "block", texto: AVISO_PP });
});

function verificarCicloRecusa(h) {
  h.runtimeMsg = "set_param(0): fora da faixa";
  assert.equal(h.ctx.recusouRuntime(), true);
  assert.equal(h.ctx.erroAtualEhRuntime, true);
  assert.deepEqual(banner(h), { display: "block", texto: "fora da faixa" });
  h.ctx.document.getElementById("fecharErro").onclick();
  assert.deepEqual(banner(h), { display: "none", texto: "" });
  h.tickRaf();
  assert.deepEqual(banner(h), { display: "none", texto: "" });
  assert.equal(h.ctx.recusouRuntime(), true);
  assert.deepEqual(banner(h), { display: "block", texto: "fora da faixa" });
  h.runtimeMsg = "";
  assert.equal(h.ctx.recusouRuntime(), false);
  assert.deepEqual(banner(h), { display: "none", texto: "" });
  assert.equal(h.ctx.erroAtualEhRuntime, false);
}

test("2. aplicar(false) e recusouRuntime() preservam aviso ativo e respeitam dispensa", async () => {
  const h = harness();
  await h.ctx.abrir("a.json");
  h.runtimeMsg = AVISO_PP;
  h.tickRaf();
  assert.deepEqual(banner(h), { display: "block", texto: AVISO_PP });
  assert.equal(await h.ctx.aplicar(false), true);
  assert.deepEqual(banner(h), { display: "block", texto: AVISO_PP });
  assert.equal(h.ctx.recusouRuntime(), false);
  assert.deepEqual(banner(h), { display: "block", texto: AVISO_PP });
  h.ctx.document.getElementById("fecharErro").onclick();
  assert.deepEqual(banner(h), { display: "none", texto: "" });
  assert.equal(await h.ctx.aplicar(false), true);
  assert.deepEqual(banner(h), { display: "none", texto: "" });
  assert.equal(h.ctx.recusouRuntime(), false);
  assert.deepEqual(banner(h), { display: "none", texto: "" });
  verificarCicloRecusa(h);
});

test("3. Dispensa por #fecharErro, limpar-e-retornar, troca de documento e limpeza ao sumir", async () => {
  const h = harness();
  await h.ctx.abrir("a.json");
  h.runtimeMsg = AVISO_PP;
  h.tickRaf();
  assert.deepEqual(banner(h), { display: "block", texto: AVISO_PP });
  h.ctx.document.getElementById("fecharErro").onclick();
  assert.deepEqual(banner(h), { display: "none", texto: "" });
  h.tickRaf();
  assert.deepEqual(banner(h), { display: "none", texto: "" });
  h.runtimeMsg = "";
  h.tickRaf();
  assert.deepEqual(banner(h), { display: "none", texto: "" });
  assert.equal(h.ctx.avisoDispensado, null);
  h.runtimeMsg = AVISO_PP;
  h.tickRaf();
  assert.deepEqual(banner(h), { display: "block", texto: AVISO_PP });
  h.ctx.document.getElementById("fecharErro").onclick();
  assert.deepEqual(banner(h), { display: "none", texto: "" });
  await h.ctx.abrir("b.json");
  assert.deepEqual(banner(h), { display: "block", texto: AVISO_PP });
  h.runtimeMsg = AVISO_GLOW;
  h.tickRaf();
  assert.deepEqual(banner(h), { display: "block", texto: AVISO_GLOW });
  h.runtimeMsg = "";
  h.tickRaf();
  assert.deepEqual(banner(h), { display: "none", texto: "" });
  assert.equal(h.ctx.erroAtualEhRuntime, false);
});

test("4. Erro HTTP/JS ativo nao e sobrescrito por acompanharQuadro() com ou sem aviso do runtime", async () => {
  const h = harness();
  await h.ctx.abrir("a.json");
  h.nextPutStatus = 500;
  h.ctx.efeito.duration = 55;
  await h.ctx.salvar();
  assert.equal(banner(h).display, "block");
  assert.match(banner(h).texto, /salvar vfx\/a\.json: HTTP 500/);
  assert.equal(h.ctx.erroAtualEhRuntime, false);
  h.runtimeMsg = "";
  h.tickRaf();
  assert.equal(banner(h).display, "block");
  assert.match(banner(h).texto, /salvar vfx\/a\.json: HTTP 500/);
  h.runtimeMsg = AVISO_PP;
  h.tickRaf();
  assert.equal(banner(h).display, "block");
  assert.match(banner(h).texto, /salvar vfx\/a\.json: HTTP 500/);
  h.ctx.document.getElementById("fecharErro").onclick();
  assert.deepEqual(banner(h), { display: "none", texto: "" });
  h.tickRaf();
  assert.deepEqual(banner(h), { display: "block", texto: AVISO_PP });
  assert.equal(h.ctx.erroAtualEhRuntime, true);
});
