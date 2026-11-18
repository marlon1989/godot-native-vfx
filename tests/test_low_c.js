// Lote C (LOW): o painel edita end e follow (funções de efeito.js, com o parser C como juiz); #12 (recargas
// concorrentes de app.js, com fetch que o teste responde na ordem que quer); vfx/*.json não ganha chave ao ser aberto.
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const vm = require("node:vm");
const { spawnSync } = require("node:child_process");
const { serializar, canonico, camadaPadrao, fimDigitado, definirSeguir, temSeguir, campoDoErro } = require("../web/efeito.js");

const RAIZ = path.join(__dirname, "..");
const dir = fs.mkdtempSync(path.join(os.tmpdir(), "vfx-low-c-"));
let n = 0;

function parseNoC(texto) {
  const bin = process.env.VFX_PARSE_CHECK;
  assert.ok(bin, "defina VFX_PARSE_CHECK com o executável parse_check (o ctest faz isso)");
  const arquivo = path.join(dir, "e" + n++ + ".json");
  fs.writeFileSync(arquivo, texto);
  return spawnSync(bin, [arquivo], { encoding: "utf8" });
}

const comCamadas = (...camadas) => ({ id: "t", duration: 60, seed: 1, layers: camadas });
const flash = (extra) => Object.assign(camadaPadrao("flash", "f", "s"), extra);
const P3D = { type: "particles3d", start: 0, life: 30, transform: [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0] };

test("end vazio (ou só espaços) tira a chave: a camada para só no fim do efeito", () => {
  for (const vazio of ["", "   "]) {
    const c = flash({ end: 30 });
    fimDigitado(c, vazio);
    assert.equal("end" in c, false, JSON.stringify(vazio));
    assert.equal(serializar(comCamadas(c)).includes('"end"'), false);
  }
  const nova = flash({});
  fimDigitado(nova, "");
  assert.equal("end" in nova, false, "vazio numa camada sem end não cria a chave");
});

test("end digitado grava número; o parser C decide: inteiro em (start, 1e6]", () => {
  const c = flash({});
  fimDigitado(c, "30");
  assert.equal(c.end, 30);
  assert.equal(parseNoC(serializar(comCamadas(c))).status, 0);
  for (const [start, ruim] of [[0, "0"], [0, "-3"], [0, "1.5"], [0, "1000001"], [5, "5"]]) {
    const d = flash({ start });
    fimDigitado(d, ruim);
    const r = parseNoC(serializar(comCamadas(d)));
    assert.equal(r.status, 1, ruim);
    assert.deepEqual(campoDoErro(r.stdout), { camada: 0, campo: "end" }, ruim);
  }
});

test("follow: desmarcar grava false (3D aceita); remarcar tira a chave; a camada 2D recusa follow", () => {
  const p = { ...P3D };
  definirSeguir(p, false);
  assert.equal(p.follow, false);
  assert.equal(parseNoC(serializar(comCamadas(p))).status, 0, "particles3d com follow false");
  definirSeguir(p, true);
  assert.equal("follow" in p, false, "remarcar tira a chave (ausente = ligado)");
  const f = flash({});
  definirSeguir(f, false);
  assert.notEqual(parseNoC(serializar(comCamadas(f))).status, 0, "flash com follow: o controle não existe nela");
});

test("temSeguir: só as camadas 3D têm o controle", () => {
  const tipos = ["flipbook", "particles", "flash", "shader", "trail", "screen", "particles3d", "trail3d"];
  assert.deepEqual(tipos.filter(temSeguir), ["particles3d", "trail3d"]);
});

// width é conhecida e vem depois de follow: sem end/follow na ordem fixa, eles cairiam depois dela (não antes).
test("ordem das chaves: end e follow logo depois de start, antes de width", () => {
  const linhas = serializar({ width: 8, follow: false, type: "particles3d", end: 50, start: 2, id: "x" }).split("\n");
  assert.deepEqual(linhas.slice(1, -1).map((l) => l.trim()),
    ['"id": "x",', '"type": "particles3d",', '"start": 2,', '"end": 50,', '"follow": false,', '"width": 8']);
});

test("vfx/*.json: mexer no vazio do painel não muda o objeto (nenhuma chave nova)", () => {
  const arquivos = fs.readdirSync(path.join(RAIZ, "vfx")).filter((a) => a.endsWith(".json"));
  assert.ok(arquivos.length >= 4, "vfx/ com os efeitos de referência");
  for (const arq of arquivos) {
    const texto = fs.readFileSync(path.join(RAIZ, "vfx", arq), "utf8");
    const obj = JSON.parse(texto), antes = serializar(obj);
    for (const c of obj.layers) {
      if (!("end" in c)) fimDigitado(c, "");
      if (!("follow" in c)) definirSeguir(c, true);
    }
    assert.deepEqual(obj, JSON.parse(texto), arq);
    assert.equal(serializar(obj), antes, arq);
  }
});

// --- #12: recargas concorrentes em app.js. Contexto vm; o fetch só responde quando o teste manda ----------------
const esperar = () => new Promise((r) => setImmediate(r));
// texto pode ser uma promessa: text() só devolve o corpo quando ela resolve (corpo adiado).
const resposta = (texto, ok = true) => ({ ok, status: ok ? 200 : 404, text: async () => texto, json: async () => JSON.parse(await texto) });
const efeitoJson = (duration, layers = []) => JSON.stringify({ id: "a", duration, seed: 1, layers });
const BASE = efeitoJson(60), VELHO = efeitoJson(30), NOVO = efeitoJson(90);
const COM_SHADER = efeitoJson(30, [{ type: "shader", start: 0, shader: "onda" }]);

function harness(textoInicial) {
  const h = { fila: [], shaders: [], carregados: [], eventSources: 0, recusar: () => false, erro: "" };
  const elementos = {};
  const el = () => ({ style: {}, options: [], hidden: false, value: "", textContent: "", append(o) { this.options.push(o); } });
  h.ctx = {
    setTimeout, clearTimeout, requestAnimationFrame: (cb) => cb(),
    fetch: (url) => new Promise((ok) => h.fila.push({ url, ok })),
    document: { getElementById: (id) => (elementos[id] ||= el()), querySelectorAll: () => [], addEventListener() {} },
    window: {}, EventSource: class { constructor() { h.eventSources++; } },
    Option: class { constructor(texto, valor) { this.textContent = texto; this.value = valor; } },
    montarPainel() {}, marcarCampo() {}, abrirSecoes() {}, rolarAte() {}, limparTira() {},
    Module: { ccall(nome, _tipo, _args, v) {
      if (nome === "vfx_load_json") { h.carregados.push(v[0]); if (h.recusar(v[0])) return 1; }
      if (nome === "vfx_load_shader") h.shaders.push([v[0], v[1]]);
      return nome === "vfx_last_error" ? h.erro : 0;
    } },
  };
  vm.createContext(h.ctx);
  for (const f of ["efeito.js", "timeline.js", "carga_shaders.js", "edicao_viva.js", "historico.js", "fila.js", "abertura.js", "app.js", "app_entrada.js"]) {
    vm.runInContext(fs.readFileSync(path.join(RAIZ, "web", f), "utf8"), h.ctx, { filename: f });
  }
  h.ctx.montarTimeline = () => {}; // timeline.js define a sua; o teste não desenha a timeline
  h.ctx.efeito = JSON.parse(textoInicial);
  h.ctx.salvo = canonico(textoInicial);
  h.ctx.ARQUIVO = "a.json";
  h.elementos = elementos;
  return h;
}

test("#12: duas recargas do mesmo arquivo; a última requisição vence mesmo se a velha chega por último", async () => {
  const h = harness(BASE), f = h.fila;
  const p1 = h.ctx.aoMudarEmDisco("a.json"); await esperar(); // f[0]: conferência da 1ª
  const p2 = h.ctx.aoMudarEmDisco("a.json"); await esperar(); // f[1]: conferência da 2ª
  f[0].ok(resposta(VELHO)); await esperar();                  // f[2]: abrir da 1ª (a velha)
  f[1].ok(resposta(NOVO)); await esperar();                   // f[3]: abrir da 2ª (a nova)
  f[3].ok(resposta(NOVO)); await esperar();
  f[2].ok(resposta(VELHO)); await esperar();
  await Promise.all([p1, p2]);
  assert.equal(h.ctx.efeito.duration, 90, "o efeito é o da recarga mais nova");
  assert.equal(JSON.parse(h.carregados.at(-1)).duration, 90, "o último vfx_load_json é o novo");
  assert.equal(h.ctx.salvo, canonico(NOVO));
});

test("#12: a recarga velha que falha (shader 404) depois de uma nova aplicada não restaura o estado de antes", async () => {
  const h = harness(BASE), f = h.fila;
  const p1 = h.ctx.aoMudarEmDisco("a.json"); await esperar(); // f[0]: conferência da velha
  f[0].ok(resposta(COM_SHADER)); await esperar();             // f[1]: abrir da velha
  f[1].ok(resposta(COM_SHADER)); await esperar();             // f[2]: shaders/onda.fs da velha
  const p2 = h.ctx.aoMudarEmDisco("a.json"); await esperar(); // f[3]: conferência da nova
  f[3].ok(resposta(NOVO)); await esperar();                   // f[4]: abrir da nova
  f[4].ok(resposta(NOVO)); await esperar();
  f[2].ok(resposta("", false)); await esperar();
  await Promise.all([p1, p2]);
  assert.equal(h.ctx.efeito.duration, 90, "a recarga nova continua no lugar");
});

test("#12: a leitura da recarga velha falha depois de a nova aplicada; o rollback não restaura o estado de antes", async () => {
  const h = harness(BASE), f = h.fila;
  const p1 = h.ctx.aoMudarEmDisco("a.json"); await esperar();  // f[0]: conferência da velha
  let falhar;
  f[0].ok(resposta(VELHO)); await esperar();                   // f[1]: abrir da velha (o corpo demora)
  f[1].ok({ ok: true, status: 200, text: () => new Promise((_, rej) => { falhar = rej; }) }); await esperar();
  const p2 = h.ctx.aoMudarEmDisco("a.json"); await esperar(); // f[2]: conferência da nova
  f[2].ok(resposta(NOVO)); await esperar();                    // f[3]: abrir da nova
  f[3].ok(resposta(NOVO)); await esperar();
  falhar(new Error("conexão caiu")); await esperar();
  await Promise.all([p1, p2]);
  assert.equal(h.ctx.efeito.duration, 90, "a recarga nova continua no lugar");
  assert.equal(h.ctx.document.getElementById("erroTexto").textContent, "", "a recarga superada não mostra o erro dela");
});

test("#12: shaders: o corpo velho chega depois da chamada nova e não é carregado", async () => {
  const h = harness(COM_SHADER), f = h.fila;
  let chegar;
  const corpoVelho = new Promise((ok) => { chegar = ok; });
  const p1 = h.ctx.carregarShaders(); await esperar(); // f[0]: fetch da 1ª, que passa e espera o corpo
  f[0].ok(resposta(corpoVelho)); await esperar();
  const p2 = h.ctx.carregarShaders(); await esperar(); // f[1]: fetch da 2ª
  f[1].ok(resposta("nova")); await esperar();
  await p2;
  chegar("velha"); await esperar();
  await p1;
  assert.deepEqual(h.shaders, [["onda", "nova"]], "o corpo velho, chegado depois, não entra no runtime");
});

test("#12: a recarga velha que termina depois da nova não limpa o histórico", async () => {
  const h = harness(BASE), f = h.fila;
  const p1 = h.ctx.aoMudarEmDisco("a.json"); await esperar(); // f[0]: conferência da velha
  f[0].ok(resposta(COM_SHADER)); await esperar();              // f[1]: abrir da velha
  f[1].ok(resposta(COM_SHADER)); await esperar();              // f[2]: shader da velha, pendente
  const p2 = h.ctx.aoMudarEmDisco("a.json"); await esperar(); // f[3]: conferência da nova
  f[3].ok(resposta(NOVO)); await esperar();                    // f[4]: abrir da nova
  f[4].ok(resposta(NOVO)); await esperar();
  h.ctx.empilharEstado(h.ctx.historico, BASE);                 // a nova já tem uma entrada no histórico
  f[2].ok(resposta("")); await esperar();                      // a velha termina por último
  await Promise.all([p1, p2]);
  assert.equal(h.ctx.historico.desfazer.length, 1, "o histórico da nova continua");
  assert.equal(h.ctx.document.getElementById("erroTexto").textContent, "", "a velha não mostra erro");
  assert.equal(h.ctx.efeito.duration, 90);
});

test("#12: shaders: a resposta velha de uma chamada superada não vence a nova", async () => {
  const h = harness(COM_SHADER), f = h.fila;
  const p1 = h.ctx.carregarShaders(); await esperar(); // f[0]
  const p2 = h.ctx.carregarShaders(); await esperar(); // f[1]
  f[1].ok(resposta("nova")); await esperar();
  f[0].ok(resposta("velha")); await esperar();
  await Promise.all([p1, p2]);
  assert.deepEqual(h.shaders, [["onda", "nova"]], "só a fonte da chamada mais nova chega ao runtime");
});

test("#12: novo() com um abrir() em voo: o abrir atrasado não sobrescreve o efeito novo", async () => {
  const h = harness(BASE), f = h.fila;
  h.ctx.confirm = () => true;
  h.ctx.prompt = () => "novo";
  const pa = h.ctx.abrir("a.json"); await esperar();   // f[0]: abrir da a.json, pendente
  const pn = h.ctx.novo(); await esperar();             // f[1]: listarEfeitos antes de criar
  f[1].ok(resposta("[]")); await esperar();             // f[2]: listarEfeitos depois de criar
  f[2].ok(resposta("[]")); await pn;
  f[0].ok(resposta(VELHO)); await pa;
  assert.equal(h.ctx.efeito.id, "novo", "o efeito é o do novo(), não o de a.json");
  assert.equal(h.ctx.ARQUIVO, "novo.json");
  assert.equal(h.ctx.document.getElementById("erroTexto").textContent, "", "o abrir superado não mostra erro");
});

test("#12: importarGodot() com um abrir() em voo: o abrir atrasado não sobrescreve o importado", async () => {
  const h = harness(BASE), f = h.fila;
  h.ctx.GodotImport = { importarTscn: () => ({ id: "imp", duration: 45, seed: 1, layers: [] }) };
  h.ctx.Module.FS = { readFile: () => "" };
  const pa = h.ctx.abrir("a.json"); await esperar();                          // f[0]: abrir da a.json, pendente
  const pi = h.ctx.importarGodot("/sprites/demo/Prefabs/imp.tscn"); await esperar(); // f[1]: listarEfeitos antes do irPara
  f[1].ok(resposta("[]")); await esperar();                                   // f[2]: listarEfeitos depois de importar
  f[2].ok(resposta("[]")); await pi;
  f[0].ok(resposta(VELHO)); await pa;
  assert.equal(h.ctx.efeito.duration, 45, "o efeito é o importado, não o de a.json");
  assert.equal(h.ctx.ARQUIVO, "imp.json");
  assert.equal(h.ctx.document.getElementById("erroTexto").textContent, "", "o abrir superado não mostra erro");
});

test("#12: desfazer e refazer (andarHistorico -> irPara): o abrir() atrasado não sobrescreve o efeito do histórico", async () => {
  for (const lado of ["desfazer", "refazer"]) {
    const h = harness(BASE), f = h.fila;
    if (lado === "desfazer") h.ctx.empilharEstado(h.ctx.historico, VELHO);
    else h.ctx.historico.refazer.push(VELHO);
    const pa = h.ctx.abrir("a.json"); await esperar(); // f[0]: abrir da a.json, pendente
    await h.ctx.andarHistorico(lado);                  // irPara(VELHO): não usa a rede
    f[0].ok(resposta(NOVO)); await pa;
    assert.equal(h.ctx.efeito.duration, 30, lado + ": o efeito é o do histórico, não o de a.json");
    assert.equal(h.ctx.document.getElementById("erroTexto").textContent, "", lado);
  }
});

const B_SHADER = efeitoJson(90, [{ type: "shader", start: 0, shader: "onda" }]);
const seletor = (h) => h.ctx.document.getElementById("efeitos");

test("#12 D1: desfazer com um abrir(b) pendente no fetch: efeito, ARQUIVO e seletor ficam os do arquivo a", async () => {
  const h = harness(BASE), f = h.fila;
  h.ctx.empilharEstado(h.ctx.historico, VELHO);
  const pa = h.ctx.abrir("b.json"); await esperar(); // f[0]: fetch de b.json, pendente
  seletor(h).value = "b.json";                        // o usuário acabou de escolher b.json no seletor
  await h.ctx.andarHistorico("desfazer");             // irPara(VELHO): supera o abrir
  f[0].ok(resposta(NOVO)); await pa;
  assert.equal(serializar(h.ctx.efeito), canonico(VELHO), "o efeito é o do histórico");
  assert.equal(h.ctx.ARQUIVO, "a.json");
  assert.equal(seletor(h).value, "a.json", "o seletor mostra o arquivo que vale");
});

test("#12 D1: importarGodot recusado pelo runtime com um abrir(b) pendente: ARQUIVO e seletor continuam a.json", async () => {
  const h = harness(BASE), f = h.fila;
  h.ctx.GodotImport = { importarTscn: () => ({ id: "imp", duration: 45, seed: 1, layers: [] }) };
  h.ctx.Module.FS = { readFile: () => "" };
  h.recusar = (texto) => JSON.parse(texto).id === "imp";
  h.erro = "recusado";
  const pa = h.ctx.abrir("b.json"); await esperar();                          // f[0]: fetch de b.json, pendente
  seletor(h).value = "b.json";
  const pi = h.ctx.importarGodot("/sprites/demo/Prefabs/imp.tscn"); await esperar(); // f[1]: listarEfeitos
  f[1].ok(resposta("[]")); await pi;                                          // irPara recusado: volta ao efeito de antes
  f[0].ok(resposta(NOVO)); await pa;
  assert.equal(serializar(h.ctx.efeito), canonico(BASE), "o efeito é o de antes");
  assert.equal(h.ctx.ARQUIVO, "a.json");
  assert.equal(seletor(h).value, "a.json");
});

test("#12 D2: desfazer com o abrir(b) já dentro do aplicar (esperando shader): efeito, ARQUIVO, salvo e seletor são do histórico", async () => {
  const h = harness(BASE), f = h.fila;
  h.ctx.empilharEstado(h.ctx.historico, VELHO);
  const pa = h.ctx.abrir("b.json"); await esperar(); // f[0]: fetch de b.json
  seletor(h).value = "b.json";
  f[0].ok(resposta(B_SHADER)); await esperar();      // f[1]: shaders/onda.fs do abrir, pendente dentro do aplicar
  assert.match(f[1].url, /shaders\/onda\.fs/);
  await h.ctx.andarHistorico("desfazer");             // irPara(VELHO): supera o abrir
  f[1].ok(resposta("fonte")); await pa;
  assert.equal(serializar(h.ctx.efeito), canonico(VELHO), "o efeito é o do histórico");
  assert.equal(h.ctx.ARQUIVO, "a.json");
  assert.equal(h.ctx.salvo, canonico(BASE));
  assert.equal(seletor(h).value, "a.json");
  assert.equal(h.carregados.at(-1), serializar(h.ctx.efeito), "o runtime tem o efeito do histórico");
});

test("#12 (guarda): um abrir() que termina sem recarga superada continua valendo", async () => {
  const h = harness(BASE), f = h.fila;
  const pa = h.ctx.abrir("a.json"); await esperar(); // f[0]: abrir da a.json
  f[0].ok(resposta(VELHO)); await pa;
  assert.equal(h.ctx.efeito.duration, 30);
  assert.equal(h.ctx.ARQUIVO, "a.json");
  assert.equal(h.ctx.salvo, canonico(VELHO));
});

test("#12 (guarda): um abrir(b) não superado grava ARQUIVO e salvo e limpa o histórico", async () => {
  const h = harness(BASE), f = h.fila;
  h.ctx.empilharEstado(h.ctx.historico, VELHO);
  const pa = h.ctx.abrir("b.json"); await esperar();
  f[0].ok(resposta(NOVO)); await pa;
  assert.equal(h.ctx.ARQUIVO, "b.json");
  assert.equal(h.ctx.salvo, canonico(NOVO));
  assert.equal(h.ctx.historico.desfazer.length, 0, "o histórico recomeça vazio");
  assert.equal(h.carregados.at(-1), serializar(h.ctx.efeito));
});

test("#12 D2 (guarda): um abrir(b) terminado não é desfeito por um desfazer posterior", async () => {
  const h = harness(BASE), f = h.fila;
  const pa = h.ctx.abrir("b.json"); await esperar();
  f[0].ok(resposta(NOVO)); await pa;                                      // b aberto por inteiro
  await h.ctx.mudar(() => { h.ctx.efeito.duration = 99; }, true, true);   // edição estrutural: entra na pilha
  await h.ctx.andarHistorico("desfazer");                                 // volta ao b recém-aberto
  assert.equal(serializar(h.ctx.efeito), canonico(NOVO), "o efeito é o de b");
  assert.equal(h.ctx.ARQUIVO, "b.json", "o desfazer não devolve o ARQUIVO de antes do abrir");
  assert.equal(h.ctx.salvo, canonico(NOVO));
});

test("#12 D2: novo() completo depois do abrir(b) preso: nenhum desfazer devolve o ARQUIVO de a", async () => {
  const h = harness(BASE), f = h.fila;
  h.ctx.confirm = () => true;
  h.ctx.prompt = () => "novo";
  h.ctx.empilharEstado(h.ctx.historico, COM_SHADER);
  const pa = h.ctx.abrir("b.json"); await esperar();
  f[0].ok(resposta(B_SHADER)); await esperar();                 // f[1]: shaders/onda.fs do abrir, preso no aplicar
  const pu = h.ctx.andarHistorico("desfazer"); await esperar(); // irPara(COM_SHADER) preso: f[2] = shaders/onda.fs
  assert.match(f[1].url + f[2].url, /shaders\/onda\.fs.*shaders\/onda\.fs/);
  const pn = h.ctx.novo(); await esperar();                     // f[3]: listarEfeitos antes de criar
  f[3].ok(resposta("[]")); await esperar();                     // f[4]: listarEfeitos depois de criar
  f[4].ok(resposta("[]")); await pn;                            // novo() completo (a geração avançou)
  f[2].ok(resposta("fonte")); await pu;                         // o irPara superado termina depois do novo()
  assert.equal(h.ctx.ARQUIVO, "novo.json", "o irPara superado não devolve o ARQUIVO de a");
  f[1].ok(resposta("fonte")); await pa;
  await h.ctx.mudar(() => { h.ctx.efeito.duration = 99; }, true, true);
  await h.ctx.andarHistorico("desfazer");                       // outro irPara: o abrir velho não é mais o em voo
  assert.equal(h.ctx.ARQUIVO, "novo.json", "um desfazer posterior não devolve o ARQUIVO de a");
  assert.equal(h.ctx.salvo, "");
});

test("#12 D2: o seletor povoado uma vez marca o '*' só no documento que vale depois do desfazer", async () => {
  const h = harness(BASE), f = h.fila;
  const pl = h.ctx.listarEfeitos(); await esperar();               // f[0]: povoa o seletor uma única vez
  f[0].ok(resposta('["a.json","b.json"]')); await pl;
  h.ctx.empilharEstado(h.ctx.historico, VELHO);
  const pa = h.ctx.abrir("b.json"); await esperar();               // f[1]
  f[1].ok(resposta(B_SHADER)); await esperar();                    // f[2]: shaders/onda.fs, abrir preso no aplicar
  await h.ctx.andarHistorico("desfazer");                          // o aplicar do irPara marca b.json "*" (ARQUIVO ainda é b)
  f[2].ok(resposta("fonte")); await pa;
  assert.equal(h.ctx.ARQUIVO, "a.json");
  assert.deepEqual(seletor(h).options.map((o) => o.textContent), ["a.json *", "b.json"], "o '*' só em a.json (VELHO difere do salvo)");
});

// Lote B: o shader do abrir(b) chega ANTES do shader do desfazer (ordem oposta à do teste acima); a carga superada do abrir
// espera a do desfazer (carregarShaders), então os dois aplicar terminam juntos.
async function desfazerSuperaAbrirQueTerminaPrimeiro() {
  const h = harness(BASE), f = h.fila;
  const pl = h.ctx.listarEfeitos(); await esperar();               // f[0]: povoa o seletor uma única vez
  f[0].ok(resposta('["a.json","b.json"]')); await pl;
  h.ctx.empilharEstado(h.ctx.historico, COM_SHADER);
  const pa = h.ctx.abrir("b.json"); await esperar();               // f[1]
  f[1].ok(resposta(B_SHADER)); await esperar();                    // f[2]: shaders/onda.fs do abrir, preso no aplicar
  const pu = h.ctx.andarHistorico("desfazer"); await esperar();    // f[3]: shaders/onda.fs do irPara, preso no aplicar
  f[2].ok(resposta("fonte")); await esperar();                     // o shader do abrir chega primeiro; a carga superada
  f[3].ok(resposta("fonte")); await Promise.all([pa, pu]);         // espera a do desfazer (carregarShaders) e termina junto
  return h;
}

test("#12 Lote B C1: o shader do abrir chega antes do do desfazer: nenhum '*' em b.json, o '*' segue em a.json", async () => {
  const h = await desfazerSuperaAbrirQueTerminaPrimeiro();
  assert.equal(h.ctx.ARQUIVO, "a.json");
  assert.deepEqual(seletor(h).options.map((o) => o.textContent), ["a.json *", "b.json"]);
  assert.equal(h.ctx.naoSalvo(), true);
});

test("#12 Lote B C2: desfazer sobre o abrir em voo (shader do abrir antes) e refazer volta ao efeito de a, nunca ao de b", async () => {
  const h = await desfazerSuperaAbrirQueTerminaPrimeiro(), f = h.fila, ate = f.length;
  const pr = h.ctx.andarHistorico("refazer"); await esperar();
  f.slice(ate).forEach((p) => p.ok(resposta("fonte")));            // se o refazer pedir o shader de b, responde
  await pr;
  assert.equal(serializar(h.ctx.efeito), canonico(BASE), "o efeito é o de a.json de antes do abrir");
  assert.equal(h.ctx.ARQUIVO, "a.json");
});

// Lote D (M2/M2b): mudar() em fila. A resposta dos shaders é do teste (h.fila), na ordem que cada caso pede.
test("M2: a falha de um mudar() depois de outro que deu certo não apaga a mudança desse", async () => {
  const h = harness(BASE), f = h.fila;
  const pa = h.ctx.editar(() => { h.ctx.efeito.layers.push({ type: "shader", start: 0, shader: "onda" }); });
  await esperar();                                                 // f[0]: shaders/onda.fs de A, pendente
  const pb = h.ctx.editarLeve(() => { h.ctx.efeito.duration = 90; }); await esperar();
  f[0].ok(resposta("", false));                                    // A falha (404): volta a BASE; B só aplica depois, na vez dela
  await Promise.all([pa, pb]);
  assert.equal(h.ctx.efeito.duration, 90, "a mudança de B continua");
  assert.equal(h.ctx.efeito.layers.length, 0, "a camada de A, que falhou, saiu");
});

test("M2b: desfazer com um mudar(…, pilha=true) em voo desfaz essa edição, e ela fica no refazer", async () => {
  const h = harness(BASE), f = h.fila;
  h.ctx.empilharEstado(h.ctx.historico, BASE);                     // a pilha tem o estado de antes da última edição
  h.ctx.efeito = JSON.parse(VELHO);
  const pa = h.ctx.editar(() => { h.ctx.efeito.duration = 90; h.ctx.efeito.layers.push({ type: "shader", start: 0, shader: "onda" }); });
  await esperar();                                                 // f[0]: shader de A, pendente dentro do aplicar
  const pu = h.ctx.andarHistorico("desfazer"); await esperar();
  f[0].ok(resposta("fonte"));
  await Promise.all([pa, pu]);
  assert.equal(h.ctx.efeito.duration, 30, "o efeito é o de antes da edição em voo");
  assert.equal(h.ctx.historico.refazer.length, 1, "a edição em voo não se perde da pilha");
  assert.equal(JSON.parse(h.ctx.historico.refazer[0]).duration, 90);
});

test("M2: dois mudar() que dão certo ficam os dois no efeito e na pilha, na ordem em que começaram", async () => {
  const h = harness(BASE), f = h.fila;
  const pa = h.ctx.editar(() => { h.ctx.efeito.layers.push({ type: "shader", start: 0, shader: "onda" }); });
  await esperar();                                                 // A: f[0] (shader) pendente
  const pb = h.ctx.editar(() => { h.ctx.efeito.duration = 90; }); await esperar();
  for (let i = 0; i < 4; i++) {                                    // responde o pedido mais novo que estiver pendente
    await esperar();
    const novo = f.filter((p) => !p.feito).at(-1);
    if (novo) { novo.feito = true; novo.ok(resposta("fonte")); }
  }
  await Promise.all([pa, pb]);
  assert.equal(h.ctx.efeito.duration, 90, "o efeito tem a mudança de B");
  assert.equal(h.ctx.efeito.layers.length, 1, "e a de A");
  // JSON: o array vem do contexto vm (outro realm) e deepStrictEqual compara protótipos.
  assert.equal(JSON.stringify(h.ctx.historico.desfazer.map((t) => JSON.parse(t).layers.length)), "[0,1]", "a pilha tem o antes de A, depois o antes de B");
});

test("M2 (editarLeve): o snapshot da edição viva é tirado na vez dela: não guarda a camada de A, que falhou", async () => {
  const h = harness(BASE), f = h.fila;
  const pa = h.ctx.editar(() => { h.ctx.efeito.layers.push({ type: "shader", start: 0, shader: "onda" }); });
  await esperar();                                                 // f[0]: shader de A, pendente
  const pb = h.ctx.editarLeve(() => { h.ctx.efeito.duration = 90; }); await esperar(); // B espera A na fila
  f[0].ok(resposta("", false)); await Promise.all([pa, pb]);      // A falha e volta a BASE; B, ainda enfileirado, só aplica agora
  h.ctx.fecharEdicaoViva();
  const entrada = JSON.parse(h.ctx.historico.desfazer.at(-1));
  assert.equal(entrada.layers.length, 0, "a entrada não tem a camada de A, que falhou");
  assert.equal(entrada.duration, 60, "a entrada é o estado de antes da edição viva");
});

test("M2 (editarLeve + editar): a viva que espera uma edição em voo entra na pilha antes da estrutural que vem depois", async () => {
  const h = harness(BASE), f = h.fila;
  const pa = h.ctx.editar(() => { h.ctx.efeito.layers.push({ type: "shader", start: 0, shader: "onda" }); });
  await esperar();                                                 // f[0]: shader de A, pendente
  const pb = h.ctx.editarLeve(() => { h.ctx.efeito.duration = 90; }); // B (viva) atrás de A
  const pc = h.ctx.editar(() => { h.ctx.efeito.layers.push({ type: "flash", start: 0 }); }); // C atrás de B
  await esperar(); await esperar();
  f[0].ok(resposta("fonte")); await esperar(); // C reutiliza o shader carregado por A
  assert.equal(f.length, 1, "a edição C não busca o shader de novo");
  await Promise.all([pa, pb, pc]);
  h.ctx.fecharEdicaoViva();
  const pilha = Array.from(h.ctx.historico.desfazer, (t) => JSON.parse(t)); // Array.from: array do realm do teste
  assert.deepEqual(pilha.map((e) => [e.layers.length, e.duration]), [[0, 60], [1, 60], [1, 90]], "antes de A, depois de A, depois de B");
});

test("M2b (desfazer): edição viva iniciada durante o desfazer espera ele; se o desfazer falha, a edição vale sobre o efeito de antes", async () => {
  const h = harness(BASE), f = h.fila;
  h.ctx.empilharEstado(h.ctx.historico, COM_SHADER);
  const pu = h.ctx.andarHistorico("desfazer"); await esperar();   // f[0]: shader de COM_SHADER, pendente no irPara
  const pe = h.ctx.editarLeve(() => { h.ctx.efeito.duration = 99; }); await esperar();
  f[0].ok(resposta("", false)); await Promise.all([pu, pe]);       // o desfazer falha e volta a BASE
  assert.equal(h.ctx.efeito.duration, 99, "a edição feita durante o desfazer vale");
  assert.equal(h.carregados.at(-1), serializar(h.ctx.efeito), "o runtime tem o efeito que vale");
});

test("C-C13: ligarControles cria um único EventSource", () => {
  const h = harness(BASE);
  h.ctx.ligarControles();
  assert.equal(h.eventSources, 1);
});

// G2: um 404 de shader no SSE não pode impedir o painel nem a barra de erro (carregarShaders continua lançando).
test("G2: SSE de shader com 404 remonta o painel e mostra o erro; o shader que falhou não vai ao runtime", async () => {
  const h = harness(COM_SHADER);
  let montou = 0;
  h.ctx.montarPainel = () => { montou++; };
  const p = h.ctx.aoMudarEmDisco("shaders/onda.fs"); await esperar();
  h.fila[0].ok(resposta("", false)); // shaders/onda.fs: 404
  await assert.doesNotReject(p, "o 404 não vira rejeição no SSE");
  assert.equal(montou, 1, "montarPainel roda mesmo com o 404");
  assert.match(h.ctx.document.getElementById("erroTexto").textContent, /shaders\/onda\.fs: HTTP 404/);
  assert.deepEqual(h.shaders, [], "nada chega ao runtime");
});

test.after(() => fs.rmSync(dir, { recursive: true, force: true }));
