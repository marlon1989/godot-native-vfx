// Caracterização da máquina MH (histórico de desfazer/refazer: historico, ocupadoHistorico, limparHistorico,
// andarHistorico, andarAgora). Carrega os scripts de web/ na ordem das tags <script src> do shell.html (lido aqui),
// para seguir valendo quando a função mudar de arquivo sem mudar este teste (G0c, C1: passa no HEAD e não muda na extração).
// Sem espera real: o contexto vm recebe um relógio falso (relogioFalso) e as promessas são drenadas com setImmediate.
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const WEB = path.join(__dirname, "..", "web");
const PAUSA_VIVA = 400; // PAUSA_DA_EDICAO_VIVA de edicao_viva.js
const efeitoJson = (seed = 1) => JSON.stringify({ id: "a", duration: 60, seed, layers: [{ type: "flash", start: 0, frames: 2 }] });
const efeitoComShader = (seed = 1) => JSON.stringify({ id: "b", duration: 60, seed, layers: [{ type: "shader", shader: "x", start: 0, frames: 2 }] });
const esperarFila = () => new Promise((r) => setImmediate(r)); // drena as promessas pendentes (ordem, não duração)

function scriptsDoShell() {
  const html = fs.readFileSync(path.join(WEB, "shell.html"), "utf8");
  return [...html.matchAll(/<script\s+src="([^"]+)"\s*>\s*<\/script>/g)].map((m) => m[1]);
}

// Relógio falso: setTimeout guarda o timer com o instante em que vence; clearTimeout o tira da lista; tick(ms)
// avança o tempo e dispara os vencidos em ordem, cada um seguido de uma volta das promessas.
function relogioFalso() {
  let agora = 0, seq = 0, timers = [];
  const setTimeoutFalso = (fn, ms) => { timers.push({ id: ++seq, quando: agora + ms, fn }); return seq; };
  const clearTimeoutFalso = (id) => { timers = timers.filter((t) => t.id !== id); };
  const proximo = (fim) => timers.filter((t) => t.quando <= fim).sort((a, b) => a.quando - b.quando || a.id - b.id)[0];
  const tick = async (ms) => {
    const fim = agora + ms;
    for (let t = proximo(fim); t; t = proximo(fim)) {
      clearTimeoutFalso(t.id);
      agora = t.quando;
      t.fn();
      await esperarFila();
    }
    agora = fim;
    await esperarFila();
  };
  return { setTimeout: setTimeoutFalso, clearTimeout: clearTimeoutFalso, tick };
}

// /vfx/<nome> devolve o texto de h.arquivos; o resto (os shaders) fica pendente, para o teste decidir quando chega.
function buscar(h, url) {
  h.pedidos.push(url);
  const nome = url.replace(/^\/vfx\//, "");
  if (url.startsWith("/vfx/") && h.arquivos[nome] !== undefined) return Promise.resolve({ ok: true, text: () => Promise.resolve(h.arquivos[nome]) });
  return new Promise(() => {});
}

// vfx_load_json recusa o texto para o qual `recusar` der true; vfx_last_error devolve h.erro.
function harness(texto, recusar = () => false) {
  const h = { recusar, erro: "runtime recusou", carregados: [], pedidos: [], arquivos: {} }, elementos = {};
  const el = () => ({ style: {}, options: [], hidden: false, value: "", textContent: "", append(o) { this.options.push(o); } });
  const relogio = relogioFalso();
  h.elementos = elementos;
  h.tick = relogio.tick;
  h.ctx = {
    setTimeout: relogio.setTimeout, clearTimeout: relogio.clearTimeout, requestAnimationFrame: (cb) => cb(),
    fetch: (url) => buscar(h, url),
    document: { getElementById: (id) => (elementos[id] ||= el()), querySelectorAll: () => [], addEventListener() {} },
    window: {}, EventSource: class {},
    Option: class { constructor(t, v) { this.textContent = t; this.value = v; } },
    Module: { ccall: (nome, _tipo, _tipos, args) => {
      if (nome === "vfx_load_json") { h.carregados.push(args[0]); if (h.recusar(args[0])) return 1; }
      return nome === "vfx_last_error" ? h.erro : 0;
    } },
  };
  vm.createContext(h.ctx);
  for (const f of scriptsDoShell()) vm.runInContext(fs.readFileSync(path.join(WEB, f), "utf8"), h.ctx, { filename: f });
  // Painel e timeline não desenham aqui: aplicar(true) chama estas funções e elas só precisam existir.
  for (const nome of ["montarPainel", "montarTimeline", "marcarCampo", "abrirSecoes", "rolarAte"]) h.ctx[nome] = () => {};
  h.ctx.efeito = JSON.parse(texto);
  h.ctx.efeitoDoPainel = h.ctx.efeito;
  h.ctx.salvo = "";
  h.ctx.ARQUIVO = "a.json";
  return h;
}

test("MH: editar empilha o estado de antes; desfazer volta a ele e põe o atual no refazer; refazer volta", async () => {
  const h = harness(efeitoJson(1));
  await h.ctx.editar(() => { h.ctx.efeito.seed = 2; });
  assert.equal(h.ctx.historico.desfazer.length, 1, "uma entrada: o estado de antes");
  assert.equal(JSON.parse(h.ctx.historico.desfazer.at(-1)).seed, 1);
  await h.ctx.andarHistorico("desfazer");
  assert.equal(h.ctx.efeito.seed, 1, "desfazer volta à seed de antes");
  assert.equal(h.ctx.historico.desfazer.length, 0);
  assert.equal(JSON.parse(h.ctx.historico.refazer.at(-1)).seed, 2, "o atual entra no refazer");
  await h.ctx.andarHistorico("refazer");
  assert.equal(h.ctx.efeito.seed, 2, "refazer volta à seed 2");
  assert.equal(h.ctx.historico.refazer.length, 0);
  assert.equal(h.ctx.historico.desfazer.length, 1);
});

test("MH: desfazer sem entrada não chama o runtime, não muda o efeito e solta a trava", async () => {
  const h = harness(efeitoJson(1));
  await h.ctx.andarHistorico("desfazer");
  assert.equal(h.ctx.efeito.seed, 1);
  assert.deepEqual(h.carregados, [], "nenhuma carga no runtime");
  assert.equal(h.ctx.ocupadoHistorico, false, "a trava volta a false");
  assert.equal(h.ctx.historico.refazer.length, 0);
});

test("MH: enquanto um desfazer aplica, o refazer seguinte é ignorado (ocupadoHistorico); depois da trava solta, roda", async () => {
  const h = harness(efeitoJson(1));
  await h.ctx.editar(() => { h.ctx.efeito.seed = 2; });
  const p1 = h.ctx.andarHistorico("desfazer");
  assert.equal(h.ctx.ocupadoHistorico, true, "a trava fecha na chamada");
  const p2 = h.ctx.andarHistorico("refazer"); // ocupado: retorna sem fazer nada
  await Promise.all([p1, p2]);
  assert.equal(h.ctx.efeito.seed, 1, "só o desfazer aplicou");
  assert.equal(h.ctx.historico.refazer.length, 1, "o refazer ignorado não mexeu na pilha");
  assert.equal(h.ctx.ocupadoHistorico, false);
  await h.ctx.andarHistorico("refazer");
  assert.equal(h.ctx.efeito.seed, 2, "com a trava solta, o refazer roda");
});

test("MH: desfazer chamado com uma edição em voo espera essa edição entrar na pilha (fila, M2b)", async () => {
  const h = harness(efeitoJson(1));
  const e = h.ctx.editar(() => { h.ctx.efeito.seed = 2; }); // ainda não entrou na pilha
  const d = h.ctx.andarHistorico("desfazer");
  await Promise.all([e, d]);
  assert.equal(h.ctx.efeito.seed, 1, "o desfazer leu a pilha depois da edição: voltou à seed 1");
  assert.equal(JSON.parse(h.ctx.historico.refazer.at(-1)).seed, 2);
});

test("MH: desfazer com uma viva em curso fecha a viva antes: ela entra na pilha e o desfazer volta a ela", async () => {
  const h = harness(efeitoJson(1));
  h.ctx.antesDaEdicaoViva();
  h.ctx.efeito.seed = 2;
  await h.ctx.andarHistorico("desfazer");
  assert.equal(h.ctx.efeito.seed, 1, "a viva virou entrada e o desfazer voltou à seed 1");
  assert.equal(h.ctx.pendente, null, "a viva fechou");
  assert.equal(JSON.parse(h.ctx.historico.refazer.at(-1)).seed, 2);
});

test("MH: desfazer com um abrir em voo (parado no shader) supera o abrir: volta ao efeito de antes e devolve ARQUIVO e salvo", async () => {
  const h = harness(efeitoJson(1));
  h.arquivos.b = efeitoComShader(7); // abrir("b") real: a camada de shader deixa aplicar(true) parado no fetch de /shaders/x.fs
  h.ctx.salvo = "salvo de antes";
  await h.ctx.editar(() => { h.ctx.efeito.seed = 2; }); // pilha: [seed 1]; efeito: seed 2
  h.ctx.abrir("b");
  await esperarFila();
  // confirma o ponto de parada: o abrir gravou os de antes e ainda está em voo no shader
  assert.ok(h.pedidos.includes("/shaders/x.fs"), "aplicar(true) parado na carga do shader");
  assert.equal(h.ctx.ARQUIVO, "b", "abrir gravou o arquivo novo");
  assert.equal(h.ctx.efeito.seed, 7, "abrir já pôs o efeito aberto");
  assert.equal(h.ctx.emAbertura.efeito.seed, 2, "emAbertura guarda o efeito de antes do abrir");
  assert.equal(h.ctx.emAbertura.arquivo, "a.json");
  await h.ctx.andarHistorico("desfazer");
  assert.equal(h.ctx.efeito.seed, 1, "o desfazer volta à seed da pilha");
  assert.equal(h.ctx.historico.desfazer.length, 0, "a entrada da pilha saiu");
  assert.equal(JSON.parse(h.ctx.historico.refazer.at(-1)).seed, 2, "o refazer recebe o efeito de antes do abrir, não o aberto (7)");
  assert.equal(h.ctx.ARQUIVO, "a.json", "ARQUIVO volta ao de antes");
  assert.equal(h.ctx.salvo, "salvo de antes", "salvo volta ao de antes");
  assert.equal(h.ctx.emAbertura, null, "o abrir superado solta emAbertura");
});

test("MH: se o runtime recusa o efeito do desfazer, a pilha não anda, o efeito fica e o motivo vai para a barra", async () => {
  const h = harness(efeitoJson(1), (texto) => JSON.parse(texto).seed === 1);
  await h.ctx.editar(() => { h.ctx.efeito.seed = 2; });
  await h.ctx.andarHistorico("desfazer");
  assert.equal(h.ctx.efeito.seed, 2, "o efeito voltou ao atual");
  assert.equal(h.ctx.historico.desfazer.length, 1, "a entrada de antes continua na pilha");
  assert.equal(h.ctx.historico.refazer.length, 0, "nada entrou no refazer");
  assert.equal(h.ctx.document.getElementById("erroTexto").textContent, "runtime recusou");
  assert.equal(h.ctx.ocupadoHistorico, false);
});

test("MH: limparHistorico cancela o fechamento agendado: uma viva nova não é fechada pelo timer de antes", async () => {
  const h = harness(efeitoJson(1));
  h.ctx.antesDaEdicaoViva(); // timer de antes agendado para o instante 400
  h.ctx.limparHistorico();
  await h.tick(200); // agora 200
  h.ctx.antesDaEdicaoViva(); // viva nova: a pausa vence em 600
  h.ctx.efeito.seed = 5;
  await h.tick(PAUSA_VIVA - 100); // agora 500: o timer antigo (400) já teria disparado
  assert.equal(h.ctx.historico.desfazer.length, 0, "a viva nova ainda não fechou");
  assert.notEqual(h.ctx.pendente, null, "a viva nova segue pendente");
  await h.tick(PAUSA_VIVA); // agora 900: a pausa da viva nova passou
  assert.equal(h.ctx.historico.desfazer.length, 1, "a viva nova fecha depois da sua pausa");
});

test("MH: limparHistorico zera as duas pilhas, a pendência e o fechamento agendado", async () => {
  const h = harness(efeitoJson(1));
  await h.ctx.editar(() => { h.ctx.efeito.seed = 2; });
  await h.ctx.andarHistorico("desfazer"); // refazer com 1 entrada
  h.ctx.antesDaEdicaoViva(); // uma viva em curso
  h.ctx.limparHistorico();
  assert.equal(h.ctx.historico.desfazer.length, 0, "pilha de desfazer vazia");
  assert.equal(h.ctx.historico.refazer.length, 0, "pilha de refazer vazia");
  assert.equal(h.ctx.pendente, null);
  assert.equal(h.ctx.fechamento, null);
});
