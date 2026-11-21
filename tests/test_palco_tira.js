"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const WEB = path.join(__dirname, "..", "web");

function harness(captureSize = 4) {
  const h = { calls: [], created: [], revoked: [], elements: {} };
  const element = () => ({
    style: {}, options: [], hidden: false, selectedIndex: 0, src: "", textContent: "",
    removeAttribute(name) { delete this[name]; },
  });
  const ccall = (name, type, args, values) => {
    h.calls.push({ name, type, args, values });
    if (name === "vfx_capture_strip") return captureSize;
    if (name === "vfx_strip_png") return 2;
    if (name === "vfx_load_json") return h.aceitar(JSON.parse(values[0])) ? 0 : 1;
    if (name === "vfx_last_error") return h.erro;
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
  for (const file of ["efeito.js", "abertura.js", "app.js", "app_entrada.js", "painel.js", "painel_uniforms.js"]) {
    vm.runInContext(fs.readFileSync(path.join(WEB, file), "utf8"), h.ctx, { filename: file });
  }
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
  const painel = h.ctx.document.getElementById("painel");
  painel.scrollTop = 420;
  h.ctx.document.getElementById("tira").src = "blob:anterior";
  h.elements.capturar.onclick();
  assert.equal(painel.scrollTop, 0);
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
  assert.equal(h.ctx.document.getElementById("erroTexto").textContent, "captura falhou");
  assert.equal(h.elements.erro.style.display, "block");
  assert.deepEqual(h.calls.map((call) => call.name), ["vfx_capture_strip"]);
  assert.equal(h.created.length, 0);
});

function navegacao() {
  const h = harness();
  const { ctx } = h;
  h.erro = "";
  h.aceitar = () => true;
  Object.assign(ctx, {
    montarPainel() {}, montarTimeline() {}, selecaoValida: (i) => i, limparHistorico() {},
    carregarShaders: async () => {}, listarEfeitos: async () => [],
    prompt: () => "novo", fetch: async (url) => ({
      ok: true, text: async () => JSON.stringify(ctx.novoEfeito(path.basename(url, ".json"))),
    }),
    GodotImport: { importarTscn: () => ctx.novoEfeito("importado") },
  });
  ctx.Module.FS = { readFile: () => "" };
  ctx.efeito = ctx.novoEfeito("anterior");
  ctx.salvo = ctx.serializar(ctx.efeito);
  ctx.ARQUIVO = "anterior.json";
  ctx.document.getElementById("tira").src = "blob:anterior";
  return h;
}

function conferirTiraLimpa(h) {
  assert.equal(Object.hasOwn(h.elements.tira, "src"), false);
  assert.deepEqual(h.revoked, ["blob:anterior"]);
}

test("Fechar tira revoga a URL e remove src", () => {
  const h = navegacao();
  h.ctx.document.getElementById("fecharTira").onclick();
  conferirTiraLimpa(h);
});

for (const [nome, trocar] of [["abrir", (ctx) => ctx.abrir("novo.json")], ["novo", (ctx) => ctx.novo()]]) {
  test(nome + " aceito limpa tira e erro", async () => {
    const h = navegacao();
    h.ctx.mostrar("erro anterior");
    await trocar(h.ctx);
    assert.equal(h.ctx.ARQUIVO, "novo.json");
    conferirTiraLimpa(h);
    assert.equal(h.elements.erro.style.display, "none");
  });

  test(nome + " recusado conserva tira e motivo", async () => {
    const h = navegacao();
    h.aceitar = (obj) => {
      h.erro = obj.id === "novo" ? 'linha 4: campo "duration" ausente ou inválido' : "";
      return !h.erro;
    };
    await trocar(h.ctx);
    assert.equal(h.ctx.ARQUIVO, "anterior.json");
    assert.equal(h.elements.tira.src, "blob:anterior");
    assert.deepEqual(h.revoked, []);
    assert.equal(h.elements.erroTexto.textContent, 'campo "duration" ausente ou inválido');
    assert.equal(h.ctx.ultimoErro, 'linha 4: campo "duration" ausente ou inválido');
  });
}

test("abrir superado no carregarShaders respeita a tira e o banner da vencedora", async () => {
  const h = navegacao();
  const { ctx } = h;
  let entrouNosShaders, liberarShaders, bloqueou = false;
  const entrou = new Promise((resolve) => { entrouNosShaders = resolve; });
  const shaders = new Promise((resolve) => { liberarShaders = resolve; });
  ctx.carregarShaders = () => {
    if (bloqueou) return Promise.resolve();
    bloqueou = true;
    entrouNosShaders();
    return shaders;
  };
  const superado = ctx.abrir("superado.json");
  await entrou;
  await ctx.abrir("vencedor.json");
  h.elements.tira.src = "blob:vencedora";
  ctx.mostrar("aviso da vencedora");
  liberarShaders();
  await superado;
  assert.equal(ctx.ARQUIVO, "vencedor.json");
  assert.equal(h.elements.tira.src, "blob:vencedora");
  assert.equal(h.ctx.document.getElementById("erroTexto").textContent, "aviso da vencedora");
  assert.deepEqual(h.revoked, ["blob:anterior"]);
});

test("importarGodot aceito limpa tira e mostra erro de shader imediatamente sem aguardar quadros", async () => {
  const h = navegacao();
  h.ctx.mostrar("erro anterior");
  h.ctx.requestAnimationFrame = () => { throw new Error("aba oculta: rAF não dispara"); };
  h.aceitar = () => { h.erro = "shader: compilação falhou"; return true; };
  await h.ctx.importarGodot("/importado.tscn");
  assert.equal(h.ctx.ARQUIVO, "importado.json");
  conferirTiraLimpa(h);
  assert.equal(h.elements.erroTexto.textContent, "shader: compilação falhou");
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
