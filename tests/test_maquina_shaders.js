// Caracterização da máquina de estado geracaoShaders (carregarShaders): o que cada chamada busca e entrega ao runtime,
// e o que uma chamada superada por outra deixa de fazer. Carrega os scripts de web/ na ordem das tags <script src> do
// shell.html (lido aqui), para seguir valendo quando a função mudar de arquivo sem mudar este teste.
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const WEB = path.join(__dirname, "..", "web");
const esperar = () => new Promise((r) => setImmediate(r));

function scriptsDoShell() {
  const html = fs.readFileSync(path.join(WEB, "shell.html"), "utf8");
  const lista = [...html.matchAll(/<script\s+src="([^"]+)"\s*>\s*<\/script>/g)].map((m) => m[1]);
  assert.ok(lista.length > 0, "shell.html sem <script src>");
  return lista;
}

// fetch só responde quando o teste manda (h.fila); vfx_load_shader vai para h.shaders. Arquivo listado e ausente: lança.
function harness(layers) {
  const h = { fila: [], shaders: [], status: {}, fonteDeEventos: null };
  const el = () => ({ style: {}, options: [], hidden: false, value: "", textContent: "", append(o) { this.options.push(o); } });
  const elementos = {};
  h.ctx = {
    setTimeout, clearTimeout, requestAnimationFrame: (cb) => cb(),
    fetch: (url) => new Promise((ok) => h.fila.push({ url, ok })),
    document: { getElementById: (id) => (elementos[id] ||= el()), querySelectorAll: () => [], addEventListener() {} },
    window: {}, EventSource: class { constructor() { h.fonteDeEventos = this; } },
    Option: class { constructor(t, v) { this.textContent = t; this.value = v; } },
    Module: { ccall(nome, _tipo, _args, v) {
      if (nome === "vfx_load_shader") {
        h.shaders.push([v[0], v[1]]);
        return h.status[v[0]] || 0;
      }
      if (nome === "vfx_shader_missing") return h.missing && h.missing[v[0]] ? 1 : 0;
      if (nome === "vfx_load_json") return h.onLoadJson ? h.onLoadJson(v[0]) : 0;
      return nome === "vfx_last_error" ? (h.erro || "") : 0;
    } },
  };
  vm.createContext(h.ctx);
  for (const f of scriptsDoShell()) vm.runInContext(fs.readFileSync(path.join(WEB, f), "utf8"), h.ctx, { filename: f });
  h.ctx.efeito = { id: "t", duration: 60, seed: 1, layers };
  return h;
}

// Resposta HTTP; lida = true quando alguém chama text(). corpo pode ser uma promessa (corpo adiado).
function resposta(corpo, status = 200) {
  const r = { ok: status >= 200 && status < 300, status, lida: false };
  r.text = async () => { r.lida = true; return corpo; };
  return r;
}

// Responde, na ordem, todo fetch ainda pendente (de qualquer chamada) até a fila parar de crescer.
async function servir(h, prefixo) {
  for (let i = 0; i < 20; i++) {
    await esperar();
    for (const p of h.fila) if (!p.feito) { p.feito = true; p.ok(resposta(prefixo + p.url)); }
  }
}
const responder = (h, i, r) => { h.fila[i].feito = true; h.fila[i].ok(r); };
const urls = (h) => h.fila.map((p) => p.url);
const DOIS = () => [{ type: "shader", start: 0, shader: "onda" }, { type: "shader", start: 0, shader: "brilho" }];
const NOVA_DOS_DOIS = [["onda", "nova:/shaders/onda.fs"], ["brilho", "nova:/shaders/brilho.fs"]];

test("MS T1: uma chamada busca cada shader distinto uma vez, na ordem das camadas, e entrega [nome, fonte]", async () => {
  const h = harness([
    { type: "shader", start: 0, shader: "onda" },
    { type: "flash", start: 0, shader: "nao_e_shader" },
    { type: "screen", start: 0 },
    { type: "screen", start: 0, shader: "tela de fundo" },
    { type: "particles3d", start: 0, material: { shader: "brilho" } },
    { type: "particles3d", start: 0 },
    { type: "shader", start: 0, shader: "onda" },
  ]);
  const p = h.ctx.carregarShaders();
  await servir(h, "f:");
  await p;
  assert.deepEqual(urls(h), ["/shaders/onda.fs", "/shaders/tela%20de%20fundo.fs", "/shaders/brilho.fs"]);
  assert.deepEqual(h.shaders, [["onda", "f:/shaders/onda.fs"], ["tela de fundo", "f:/shaders/tela%20de%20fundo.fs"],
    ["brilho", "f:/shaders/brilho.fs"]]);
});

test("MS T2: superada enquanto espera o fetch: a velha não lê o corpo nem segue; a nova carrega tudo", async () => {
  const h = harness(DOIS());
  const p1 = h.ctx.carregarShaders(); await esperar(); // f[0]: onda da velha
  const p2 = h.ctx.carregarShaders(); await esperar(); // f[1]: onda da nova
  const velha = resposta("velha");
  responder(h, 0, velha); await esperar();            // a velha recebe a resposta já superada
  await servir(h, "nova:");
  await Promise.all([p1, p2]);
  assert.equal(velha.lida, false, "a chamada superada não lê o corpo");
  assert.deepEqual(urls(h), ["/shaders/onda.fs", "/shaders/onda.fs", "/shaders/brilho.fs"], "a velha não busca o próximo");
  assert.deepEqual(h.shaders, NOVA_DOS_DOIS);
});

test("MS T3: superada entre o fetch e o text(): o corpo velho não entra e a velha não segue", async () => {
  const h = harness(DOIS());
  let chegar;
  const p1 = h.ctx.carregarShaders(); await esperar();               // f[0]: onda da velha
  responder(h, 0, resposta(new Promise((ok) => { chegar = ok; }))); await esperar(); // velha presa no text()
  const p2 = h.ctx.carregarShaders(); await esperar();               // f[1]: onda da nova, ainda sem resposta
  chegar("velha"); await esperar();                                  // o corpo velho chega antes da resposta nova
  await servir(h, "nova:");
  await Promise.all([p1, p2]);
  assert.deepEqual(urls(h), ["/shaders/onda.fs", "/shaders/onda.fs", "/shaders/brilho.fs"], "a velha não busca o próximo");
  assert.deepEqual(h.shaders, NOVA_DOS_DOIS);
});

test("MS T4: HTTP não-ok na chamada atual rejeita com 'shaders/<nome>.fs: HTTP <status>' e para a lista", async () => {
  const h = harness(DOIS());
  let erro = null;
  const p = h.ctx.carregarShaders().catch((e) => { erro = e; });
  await esperar();
  const falha = resposta("corpo de erro", 500);
  responder(h, 0, falha);
  for (let i = 0; i < 5; i++) await esperar();
  assert.deepEqual(urls(h), ["/shaders/onda.fs"], "os shaders seguintes não são buscados");
  await p;
  assert.ok(erro instanceof vm.runInContext("Error", h.ctx), "rejeita com um Error (do contexto da página)");
  assert.equal(erro.message, "shaders/onda.fs: HTTP 500");
  assert.equal(falha.lida, false, "o corpo do erro não é lido");
  assert.deepEqual(h.shaders, [], "nada chega ao runtime");
});

test("MS T5: 404 de uma chamada já superada resolve sem lançar e não carrega nada dela", async () => {
  const h = harness(DOIS());
  const p1 = h.ctx.carregarShaders(); await esperar(); // f[0]: onda da velha
  const p2 = h.ctx.carregarShaders(); await esperar(); // f[1]: onda da nova
  responder(h, 0, resposta("", 404));
  const velha = assert.doesNotReject(p1, "a chamada superada não propaga o 404"); // termina junto com a nova (T6)
  await servir(h, "nova:");
  await p2;
  await velha;
  assert.deepEqual(urls(h), ["/shaders/onda.fs", "/shaders/onda.fs", "/shaders/brilho.fs"]);
  assert.deepEqual(h.shaders, NOVA_DOS_DOIS);
});

// Quem esperava a superada (aplicar) entrega o efeito atual ao runtime: ela só termina quando os shaders da nova chegaram,
// e com o erro dela; senão uma edição com shader "daria certo" sem o shader.
test("MS T6: a superada termina só depois da nova, e rejeita com o erro da nova", async () => {
  const h = harness(DOIS());
  let velhaTerminou = false, erro = null;
  const p1 = h.ctx.carregarShaders().then(() => { velhaTerminou = true; }, (e) => { erro = e; }); await esperar();
  h.ctx.carregarShaders().catch(() => {}); await esperar(); // f[1]: onda da nova
  responder(h, 0, resposta("velha")); for (let i = 0; i < 5; i++) await esperar();
  assert.equal(velhaTerminou || erro !== null, false, "a superada ainda espera pela nova");
  responder(h, 1, resposta("", 404));
  await p1;
  assert.equal(velhaTerminou, false);
  assert.equal(erro && erro.message, "shaders/onda.fs: HTTP 404", "o erro da nova chega a quem esperava a superada");
});

const AB = () => ["A", "B"].map((shader) => ({ type: "shader", start: 0, shader }));

async function carregar(h, iniciar = h.ctx.carregarShaders) {
  const p = iniciar();
  await servir(h, "fonte:");
  await p;
}

test("Lote 2: cache evita fetch e load, e SSE real invalida só A", async () => {
  const h = harness(AB());
  await carregar(h);
  await carregar(h);
  assert.deepEqual(urls(h), ["/shaders/A.fs", "/shaders/B.fs"]);
  assert.deepEqual(h.shaders.map(([nome]) => nome), ["A", "B"]);
  h.ctx.montarPainel = () => {};
  h.ctx.ligarControles();
  await carregar(h, () => h.fonteDeEventos.onmessage({ data: "shaders/A.fs" }));
  assert.deepEqual(urls(h), ["/shaders/A.fs", "/shaders/B.fs", "/shaders/A.fs"]);
  assert.deepEqual(h.shaders.map(([nome]) => nome), ["A", "B", "A"]);
});

test("Lote 2: shader recusado pelo runtime é buscado e entregue novamente", async () => {
  const h = harness(AB());
  h.status.A = 1;
  await carregar(h);
  h.status.A = 0;
  await carregar(h);
  await carregar(h);
  assert.deepEqual(urls(h), ["/shaders/A.fs", "/shaders/B.fs", "/shaders/A.fs"]);
  assert.deepEqual(h.shaders.map(([nome]) => nome), ["A", "B", "A"]);
});

test("DESC-004: shader em cache JS mas evictado no runtime é reinstalado sem novo fetch", async () => {
  const h = harness(AB());
  h.missing = {};
  await carregar(h);
  h.missing.A = 1;
  await carregar(h);
  assert.deepEqual(urls(h), ["/shaders/A.fs", "/shaders/B.fs"]);
  assert.deepEqual(h.shaders, [["A", "fonte:/shaders/A.fs"], ["B", "fonte:/shaders/B.fs"], ["A", "fonte:/shaders/A.fs"]]);
});

test("DESC-004: aplicar(true) reinstala shader pendente após vfx_load_json liberar 32/32 pins e reporta erro se persistir", async () => {
  const h = harness([{ type: "shader", start: 0, shader: "novo" }]);
  h.ctx.montarPainel = () => {};
  h.ctx.montarTimeline = () => {};
  h.ctx.marcarCampo = () => {};
  h.status.novo = 1;
  h.erro = "shaders demais";
  h.onLoadJson = () => { h.status.novo = 0; h.erro = ""; return 0; };
  const p = h.ctx.aplicar(true);
  await servir(h, "f:");
  assert.equal(await p, true);
  assert.deepEqual(urls(h), ["/shaders/novo.fs"]);
  assert.deepEqual(h.shaders, [["novo", "f:/shaders/novo.fs"], ["novo", "f:/shaders/novo.fs"]]);
  assert.equal(h.ctx.document.getElementById("erroTexto").textContent, "");

  const hErr = harness([{ type: "shader", start: 0, shader: "ruim" }]);
  hErr.ctx.montarPainel = () => {};
  hErr.ctx.montarTimeline = () => {};
  hErr.ctx.marcarCampo = () => {};
  hErr.status.ruim = 1;
  hErr.erro = "ruim.fs: falha persistente";
  hErr.onLoadJson = () => 0;
  const pErr = hErr.ctx.aplicar(true);
  await servir(hErr, "f:");
  await pErr;
  assert.equal(hErr.ctx.document.getElementById("erroTexto").textContent, "ruim.fs: falha persistente");
});
