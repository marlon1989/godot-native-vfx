// Caracterização de abrir() (a máquina de abertura de arquivo): o que uma abertura bem-sucedida, recusada pelo servidor,
// com JSON inválido, recusada pelo runtime ou superada por outra deixa no estado. Carrega os scripts de web/ na ordem das
// tags <script src> do shell.html (lido aqui), para seguir valendo quando a função mudar de arquivo sem mudar este teste.
// Os textos esperados de `salvo` e do runtime são literais (formato canônico de serializar), não a saída de canonico().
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

// Textos de efeito como o servidor os entrega (compactos, fora do formato canônico).
const JSON_A = JSON.stringify({ id: "a", duration: 30, seed: 1, layers: [] });
const JSON_B = JSON.stringify({ id: "b", duration: 90, seed: 1, layers: [] });
const JSON_C = JSON.stringify({ id: "c", duration: 45, seed: 1, layers: [] });
const JSON_B_SHADER = JSON.stringify({ id: "b", duration: 90, seed: 1, layers: [{ type: "shader", start: 0, shader: "onda" }] });
// Formato canônico (serializar): o que `salvo` e o runtime recebem.
const SALVO_A = '{\n  "id": "a",\n  "duration": 30,\n  "seed": 1,\n  "layers": []\n}';
const SALVO_B = '{\n  "id": "b",\n  "duration": 90,\n  "seed": 1,\n  "layers": []\n}';
const SALVO_C = '{\n  "id": "c",\n  "duration": 45,\n  "seed": 1,\n  "layers": []\n}';
const SALVO_B_SHADER = '{\n  "id": "b",\n  "duration": 90,\n  "seed": 1,\n  "layers": [\n    {\n      "type": "shader",\n      "start": 0,\n      "shader": "onda"\n    }\n  ]\n}';

// fetch só responde quando o teste manda (h.fila). vfx_load_json recusa se h.recusar disser; erro = motivo do runtime.
function harness() {
  const h = { fila: [], carregados: [], shaders: [], limpezas: 0, erro: "", recusar: () => false, elementos: {} };
  const el = () => ({ style: {}, options: [], hidden: false, value: "", textContent: "", append(o) { this.options.push(o); } });
  h.ctx = {
    setTimeout, clearTimeout, requestAnimationFrame: (cb) => cb(),
    fetch: (url) => new Promise((ok) => h.fila.push({ url, ok })),
    document: { getElementById: (id) => (h.elementos[id] ||= el()), querySelectorAll: () => [], addEventListener() {} },
    window: {}, EventSource: class {}, Option: class { constructor(t, v) { this.textContent = t; this.value = v; } },
    Module: { ccall(nome, _tipo, _args, v) {
      if (nome === "vfx_load_json") { h.carregados.push(v[0]); if (h.recusar(v[0])) return 1; }
      if (nome === "vfx_load_shader") h.shaders.push([v[0], v[1]]);
      return nome === "vfx_last_error" ? h.erro : 0;
    } },
  };
  vm.createContext(h.ctx);
  for (const f of scriptsDoShell()) vm.runInContext(fs.readFileSync(path.join(WEB, f), "utf8"), h.ctx, { filename: f });
  // Stubs da página (painel e timeline desenham no DOM; o teste não os exercita). Depois da carga: os scripts os definem.
  Object.assign(h.ctx, { montarPainel() {}, montarTimeline() {}, marcarCampo() {}, abrirSecoes() {}, rolarAte() {} });
  h.limparReal = h.ctx.limparHistorico; // o de web/historico.js (também zera fechamento e pendente), para quem precisa dele
  h.ctx.limparHistorico = () => { h.limpezas++; };
  return h;
}

// Estado de partida: efeito A aberto como a.json, salvo = A, seleção na camada 1.
function comA(h) {
  h.ctx.efeito = JSON.parse(JSON_A);
  h.ctx.salvo = SALVO_A;
  h.ctx.ARQUIVO = "a.json";
  h.ctx.selecionada = 1;
  return h;
}

const resposta = (texto, status = 200) => ({ ok: status >= 200 && status < 300, status, text: async () => texto });
const erroDe = (h) => h.elementos.erro.textContent;

function confereAntes(h, antes) {
  assert.equal(h.ctx.efeito, antes, "efeito de antes (mesmo objeto)");
  assert.equal(h.ctx.salvo, SALVO_A, "salvo de antes");
  assert.equal(h.ctx.ARQUIVO, "a.json", "ARQUIVO de antes");
  assert.equal(h.ctx.selecionada, 1, "seleção de antes");
  assert.equal(h.ctx.emAbertura, null, "emAbertura limpo");
  assert.equal(h.elementos.efeitos.value, "a.json", "seletor de arquivos de volta a a.json");
}

test("a) sucesso: efeito, salvo e ARQUIVO são os do arquivo; seleção -1; limparHistorico uma vez; emAbertura null", async () => {
  const h = comA(harness());
  const p = h.ctx.abrir("b.json"); await esperar();
  h.fila[0].ok(resposta(JSON_B));
  await p;
  assert.equal(h.ctx.efeito.id, "b");
  assert.equal(h.ctx.efeito.duration, 90);
  assert.equal(h.ctx.salvo, SALVO_B, "salvo = texto canônico do arquivo");
  assert.equal(h.ctx.ARQUIVO, "b.json");
  assert.equal(h.ctx.selecionada, -1);
  assert.equal(h.ctx.emAbertura, null);
  assert.equal(h.limpezas, 1, "limparHistorico uma vez");
  assert.deepEqual(h.carregados, [SALVO_B], "o runtime recebe o canônico, uma vez");
  assert.equal(erroDe(h), "");
});

// Servidor (server/serve.py), verificado em 2026-11-08: GET de vfx/<nome>.json com leitura negada (PermissionError)
// responde 404 "File not found" (send_head de http.server, Python 3.12.10, trata o OSError do open()); sem a negação
// responde 200. Por isso o arquivo sem permissão chega a abrir() como HTTP 404, igual ao inexistente.
test("b) HTTP 404: mantém efeito, salvo, ARQUIVO e seleção de antes e mostra 'vfx/b.json: HTTP 404'", async () => {
  const h = comA(harness());
  const antes = h.ctx.efeito;
  const p = h.ctx.abrir("b.json"); await esperar();
  h.fila[0].ok(resposta("corpo de erro", 404));
  await p;
  confereAntes(h, antes);
  assert.equal(h.limpezas, 0);
  assert.deepEqual(h.carregados, [], "o runtime não é chamado");
  assert.equal(erroDe(h), "vfx/b.json: HTTP 404");
});

test("c) JSON inválido: mantém efeito, salvo, ARQUIVO e seleção de antes e mostra 'vfx/b.json: <erro do parser>'", async () => {
  const h = comA(harness());
  const antes = h.ctx.efeito;
  const p = h.ctx.abrir("b.json"); await esperar();
  h.fila[0].ok(resposta("{ isto nao e json"));
  await p;
  confereAntes(h, antes);
  assert.equal(h.limpezas, 0);
  assert.deepEqual(h.carregados, []);
  assert.ok(erroDe(h).startsWith("vfx/b.json: "), erroDe(h));
  assert.ok(erroDe(h).length > "vfx/b.json: ".length, "a mensagem do parser não fica vazia");
});

test("d) runtime recusa (vfx_load_json != 0): restaura efeito, salvo, ARQUIVO e seleção de antes; mostra o motivo", async () => {
  const h = comA(harness());
  h.recusar = () => true;
  h.erro = "motivo do runtime";
  const antes = h.ctx.efeito;
  const p = h.ctx.abrir("b.json"); await esperar();
  h.fila[0].ok(resposta(JSON_B));
  await p;
  confereAntes(h, antes);
  assert.equal(h.limpezas, 0, "sem limparHistorico na recusa");
  assert.deepEqual(h.carregados, [SALVO_B], "o runtime foi chamado uma vez, com B");
  assert.equal(erroDe(h), "motivo do runtime");
});

test("e1) dois abrir(): b superada responde 404 depois de c; b não mostra erro nem restaura; vale c", async () => {
  const h = comA(harness());
  const pb = h.ctx.abrir("b.json"); await esperar();   // fila[0]: b
  const pc = h.ctx.abrir("c.json"); await esperar();   // fila[1]: c
  h.fila[1].ok(resposta(JSON_C)); await pc;
  h.fila[0].ok(resposta("nao lido", 404)); await pb;
  assert.equal(erroDe(h), "", "a superada não mostra erro");
  assert.equal(h.ctx.efeito.id, "c");
  assert.equal(h.ctx.salvo, SALVO_C);
  assert.equal(h.ctx.ARQUIVO, "c.json");
  assert.equal(h.ctx.selecionada, -1);
  assert.equal(h.ctx.emAbertura, null);
  assert.equal(h.limpezas, 1);
  assert.deepEqual(h.carregados, [SALVO_C], "o runtime só recebe c");
});

test("e2) dois abrir(): b superada chega com texto válido antes de c; b não chega ao runtime; vale c", async () => {
  const h = comA(harness());
  const pb = h.ctx.abrir("b.json"); await esperar();
  const pc = h.ctx.abrir("c.json"); await esperar();
  h.fila[0].ok(resposta(JSON_B)); await pb;
  h.fila[1].ok(resposta(JSON_C)); await pc;
  assert.equal(erroDe(h), "");
  assert.equal(h.ctx.ARQUIVO, "c.json");
  assert.equal(h.ctx.salvo, SALVO_C);
  assert.equal(h.ctx.emAbertura, null);
  assert.equal(h.limpezas, 1);
  assert.deepEqual(h.carregados, [SALVO_C]);
});

test("e3) abrir(b) superada enquanto aplicar espera o shader: b é recusada pelo runtime e não restaura; vale c", async () => {
  const h = comA(harness());
  let chamadas = 0;
  h.recusar = () => ++chamadas === 2; // 1ª chamada do runtime (c) aceita; a 2ª (b, já superada) é recusada
  const pb = h.ctx.abrir("b.json"); await esperar();          // fila[0]: b
  h.fila[0].ok(resposta(JSON_B_SHADER)); await esperar();     // fila[1]: shader onda de b, em voo
  const pc = h.ctx.abrir("c.json"); await esperar();          // fila[2]: c
  h.fila[2].ok(resposta(JSON_C)); await pc;
  h.fila[1].ok(resposta("fonte da onda")); await pb;
  assert.equal(h.ctx.efeito.id, "c", "a superada não restaura o efeito de antes");
  assert.equal(h.ctx.ARQUIVO, "c.json", "a superada não restaura ARQUIVO");
  assert.equal(h.ctx.salvo, SALVO_C);
  assert.equal(h.ctx.selecionada, -1);
  assert.equal(h.ctx.emAbertura, null);
  assert.equal(h.limpezas, 1, "só c limpa o histórico");
});

test("f) com aplicar em voo (espera o shader), emAbertura guarda o estado de antes; ao terminar volta a null", async () => {
  const h = comA(harness());
  const antes = h.ctx.efeito;
  const p = h.ctx.abrir("b.json"); await esperar();
  h.fila[0].ok(resposta(JSON_B_SHADER)); await esperar();   // aplicar espera carregarShaders: fila[1] é o shader
  assert.equal(h.fila[1].url, "/shaders/onda.fs");
  const em = h.ctx.emAbertura;
  assert.equal(em.minha, 1);
  assert.equal(em.efeito, antes, "snapshot: efeito de antes");
  assert.equal(em.arquivo, "a.json", "snapshot: ARQUIVO de antes");
  assert.equal(em.salvo, SALVO_A, "snapshot: salvo de antes");
  assert.equal(em.selecionada, 1, "snapshot: seleção de antes");
  assert.equal(h.ctx.ARQUIVO, "b.json", "ARQUIVO já é o de b enquanto aplicar está em voo");
  assert.equal(h.limpezas, 0);
  h.fila[1].ok(resposta("fonte da onda")); await p;
  assert.equal(h.ctx.emAbertura, null);
  assert.equal(h.ctx.ARQUIVO, "b.json");
  assert.equal(h.ctx.salvo, SALVO_B_SHADER);
  assert.equal(h.limpezas, 1);
  assert.deepEqual(h.shaders, [["onda", "fonte da onda"]]);
  assert.deepEqual(h.carregados, [SALVO_B_SHADER]);
});

// G5: abrir(c) sobre abrir(b) em voo (b já gravou efeito, ARQUIVO e salvo). Se c falha, volta ao a (o de antes de b), não ao b,
// e entrega o a de novo ao runtime (que pode estar com o b). A seleção não é conferida: o restauro a ajusta ao efeito (sem camadas).
function confereVoltaAoA(h, antes, erro) {
  assert.equal(h.ctx.efeito, antes, "efeito volta ao a (mesmo objeto), não ao b");
  assert.equal(h.ctx.ARQUIVO, "a.json", "ARQUIVO volta ao de antes de b");
  assert.equal(h.ctx.salvo, SALVO_A, "salvo volta ao de antes de b");
  assert.equal(h.ctx.emAbertura, null, "emAbertura limpo");
  assert.equal(h.elementos.efeitos.value, "a.json", "seletor de volta a a.json");
  assert.equal(h.carregados.at(-1), SALVO_A, "o runtime recebe o a de novo");
  assert.equal(h.limpezas, 0, "sem limparHistorico: o histórico ainda é o do a");
  assert.equal(erroDe(h), erro);
}

test("G5-a: abrir(c) com HTTP 404 sobre abrir(b) parado no shader: volta ao a", async () => {
  const h = comA(harness());
  const antes = h.ctx.efeito;
  const pb = h.ctx.abrir("b.json"); await esperar();          // fila[0]: b
  h.fila[0].ok(resposta(JSON_B_SHADER)); await esperar();     // fila[1]: shader onda de b, em voo
  const pc = h.ctx.abrir("c.json"); await esperar();          // fila[2]: c
  h.fila[2].ok(resposta("nao lido", 404)); await pc;
  confereVoltaAoA(h, antes, "vfx/c.json: HTTP 404");
  h.fila[1].ok(resposta("fonte da onda")); await pb;          // b superada termina: não restaura nada
  assert.equal(h.ctx.efeito, antes);
  assert.equal(h.ctx.ARQUIVO, "a.json");
  assert.equal(h.ctx.salvo, SALVO_A);
});

test("G5-b: abrir(c) recusado pelo runtime sobre abrir(b) parado no shader: volta ao a e mostra o motivo", async () => {
  const h = comA(harness());
  // o erro do runtime vale só para a carga recusada: o restauro aceito o apaga, e só mostrar(motivo) o devolve à barra
  h.recusar = (texto) => { h.erro = texto === SALVO_C ? "motivo do runtime" : ""; return texto === SALVO_C; };
  const antes = h.ctx.efeito;
  const pb = h.ctx.abrir("b.json"); await esperar();
  h.fila[0].ok(resposta(JSON_B_SHADER)); await esperar();
  const pc = h.ctx.abrir("c.json"); await esperar();
  h.fila[2].ok(resposta(JSON_C)); await pc;
  confereVoltaAoA(h, antes, "motivo do runtime");
  h.fila[1].ok(resposta("fonte da onda")); await pb;
  assert.equal(h.ctx.efeito, antes);
  assert.equal(h.ctx.ARQUIVO, "a.json");
});

// F1: a cadeia b -> c -> d. Quando d falha, b e c já foram superados: o de antes é o de a, não o de b.
test("F1: abrir(d) recusado (404) com b parado no shader e c em voo: volta ao a, não ao b", async () => {
  const h = comA(harness());
  const antes = h.ctx.efeito;
  const pb = h.ctx.abrir("b.json"); await esperar();          // fila[0]: b
  h.fila[0].ok(resposta(JSON_B_SHADER)); await esperar();     // fila[1]: shader onda de b, em voo
  const pc = h.ctx.abrir("c.json"); await esperar();          // fila[2]: c, em voo
  const pd = h.ctx.abrir("d.json"); await esperar();          // fila[3]: d
  h.fila[3].ok(resposta("nao lido", 404)); await pd;
  assert.equal(h.ctx.efeito, antes, "volta ao a (mesmo objeto), não ao b");
  assert.equal(h.ctx.ARQUIVO, "a.json", "ARQUIVO de a");
  assert.equal(h.ctx.salvo, SALVO_A, "salvo de a");
  assert.equal(h.ctx.emAbertura, null, "emAbertura limpo");
  h.fila[2].ok(resposta(JSON_C)); await pc;                   // c superada: não restaura nada
  h.fila[1].ok(resposta("fonte da onda")); await pb;          // b superada: não restaura nada
  assert.equal(h.ctx.efeito, antes);
  assert.equal(h.ctx.ARQUIVO, "a.json");
});

// F1b: um irPara em voo sobre abrir(b) não tira o "antes do abrir": se um abrir(c) seguinte falha, volta ao a (decisão do
// usuário), nunca a b.json com o conteúdo do irPara (um Salvar ali gravaria o x dentro de b.json).
test("F1b: abrir(c) recusado (404) com b parado no shader e um irPara em voo: volta ao a, não a b.json com o x", async () => {
  const h = comA(harness());
  const antes = h.ctx.efeito;
  const JSON_X = JSON.stringify({ id: "x", duration: 10, seed: 1, layers: [{ type: "shader", start: 0, shader: "onda" }] });
  const pb = h.ctx.abrir("b.json"); await esperar();
  h.fila[0].ok(resposta(JSON_B_SHADER)); await esperar();     // fila[1]: shader onda de b, em voo
  const pi = h.ctx.irPara(JSON_X); await esperar();           // fila[2]: shader onda do x, irPara em voo
  const pc = h.ctx.abrir("c.json"); await esperar();          // fila[3]: c
  h.fila[3].ok(resposta("nao lido", 404)); await pc;
  assert.equal(h.ctx.efeito, antes, "volta ao a (mesmo objeto), não ao x");
  assert.equal(h.ctx.ARQUIVO, "a.json", "ARQUIVO de a, não b.json");
  assert.equal(h.ctx.salvo, SALVO_A, "salvo de a");
  assert.equal(h.ctx.emAbertura, null, "emAbertura limpo");
  h.fila[2].ok(resposta("fonte")); await pi;                  // o irPara superado termina: não muda o estado
  h.fila[1].ok(resposta("fonte da onda")); await pb;
  assert.equal(h.ctx.efeito, antes);
  assert.equal(h.ctx.ARQUIVO, "a.json");
  assert.equal(h.ctx.salvo, SALVO_A);
});

// F1c: o irPara que superou o abrir(b) é recusado pelo runtime e o restauro deixa o b aberto. O abrir(b) já não está em voo:
// um abrir(d) que falha depois volta ao b (com as edições feitas nele), não ao a de antes do b.
test("F1c: irPara recusado sobre abrir(b) em voo deixa o b aberto; abrir(d) 404 depois volta ao b editado", async () => {
  const h = comA(harness());
  h.recusar = (texto) => JSON.parse(texto).id === "x";
  const JSON_X = JSON.stringify({ id: "x", duration: 10, seed: 1, layers: [] });
  const pb = h.ctx.abrir("b.json"); await esperar();
  h.fila[0].ok(resposta(JSON_B_SHADER)); await esperar();     // fila[1]: shader onda de b, em voo
  const pi = h.ctx.irPara(JSON_X); await esperar();           // o runtime recusa o x; o restauro volta ao b e pede o shader: fila[2]
  h.fila[2].ok(resposta("fonte")); await pi;
  h.fila[1].ok(resposta("fonte da onda")); await pb;          // o abrir(b) superado termina: não muda o estado
  assert.equal(h.ctx.efeito.id, "b", "o b ficou aberto depois do irPara recusado");
  assert.equal(h.ctx.ARQUIVO, "b.json");
  assert.equal(h.ctx.emAbertura, null, "nenhum abrir em voo: o irPara recusado soltou o emAbertura");
  h.ctx.efeito.seed = 77;                                     // edição do usuário no b
  const pd = h.ctx.abrir("d.json"); await esperar();          // fila[3]: d
  h.fila[3].ok(resposta("nao lido", 404)); await pd;
  assert.equal(h.ctx.efeito.id, "b", "volta ao b, não ao a de antes dele");
  assert.equal(h.ctx.efeito.seed, 77, "a edição feita no b não se perde");
  assert.equal(h.ctx.ARQUIVO, "b.json");
});

// F1d: dois irPara sobrepostos sobre abrir(b) em voo (o x com shader, o y sem): o y é o mais novo e termina antes. Nenhum abrir
// segue em voo, então o abrir(d) que falha depois volta ao y editado, não ao a de antes do b.
test("F1d: dois irPara sobrepostos sobre abrir(b) em voo; abrir(d) 404 depois volta ao y editado", async () => {
  const h = comA(harness());
  const JSON_X = JSON.stringify({ id: "x", duration: 10, seed: 1, layers: [{ type: "shader", start: 0, shader: "onda" }] });
  const JSON_Y = JSON.stringify({ id: "y", duration: 10, seed: 1, layers: [] });
  const pb = h.ctx.abrir("b.json"); await esperar();
  h.fila[0].ok(resposta(JSON_B_SHADER)); await esperar();     // fila[1]: shader onda de b, em voo
  const px = h.ctx.irPara(JSON_X); await esperar();           // fila[2]: shader onda do x, em voo
  await h.ctx.irPara(JSON_Y);                                 // o y supera o x e termina na hora (sem shader)
  h.fila[2].ok(resposta("fonte")); await px;                  // o x superado termina
  h.fila[1].ok(resposta("fonte da onda")); await pb;          // o abrir(b) superado termina
  assert.equal(h.ctx.efeito.id, "y");
  assert.equal(h.ctx.emAbertura, null, "o irPara mais novo terminou: nenhum abrir segue em voo");
  h.ctx.efeito.seed = 99;                                     // edição do usuário no y
  const pd = h.ctx.abrir("d.json"); await esperar();          // fila[3]: d
  h.fila[3].ok(resposta("nao lido", 404)); await pd;
  assert.equal(h.ctx.efeito.id, "y", "volta ao y, não ao a de antes do b");
  assert.equal(h.ctx.efeito.seed, 99, "a edição feita no y não se perde");
});

// Pendência (a): dois irPara sobrepostos sobre abrir(b) em voo. O y supera o x, que já tinha superado o b: ao terminar, o
// arquivo e o salvo voltam aos de antes do b (a.json), não ficam b.json com o conteúdo do y (um Salvar gravaria o y em b.json).
test("P-a: dois irPara sobre abrir(b) em voo: o mais novo devolve ARQUIVO e salvo de antes do b", async () => {
  const h = comA(harness());
  const JSON_X = JSON.stringify({ id: "x", duration: 10, seed: 1, layers: [{ type: "shader", start: 0, shader: "onda" }] });
  const JSON_Y = JSON.stringify({ id: "y", duration: 10, seed: 1, layers: [] });
  const pb = h.ctx.abrir("b.json"); await esperar();
  h.fila[0].ok(resposta(JSON_B_SHADER)); await esperar();     // fila[1]: shader onda de b, em voo
  const px = h.ctx.irPara(JSON_X); await esperar();           // fila[2]: shader onda do x, em voo
  assert.equal(await h.ctx.irPara(JSON_Y), true);
  assert.equal(h.ctx.ARQUIVO, "a.json", "não fica b.json com o y");
  assert.equal(h.ctx.salvo, SALVO_A);
  h.fila[2].ok(resposta("fonte")); assert.equal(await px, false, "o x superado não dá certo para quem o chamou");
  h.fila[1].ok(resposta("fonte da onda")); await pb;
  assert.equal(h.ctx.efeito.id, "y");
  assert.equal(h.ctx.ARQUIVO, "a.json");
});

// Pendência (b): um desfazer em voo superado por abrir(c) que falha (o estado volta ao a) não anda a pilha.
test("P-b: desfazer em voo superado por abrir(c) 404 sobre abrir(b): a pilha não anda", async () => {
  const h = comA(harness());
  const JSON_X = JSON.stringify({ id: "x", duration: 10, seed: 1, layers: [{ type: "shader", start: 0, shader: "onda" }] });
  h.ctx.empilharEstado(h.ctx.historico, JSON_X);
  const pb = h.ctx.abrir("b.json"); await esperar();
  h.fila[0].ok(resposta(JSON_B_SHADER)); await esperar();     // fila[1]: shader onda de b, em voo
  const pd = h.ctx.andarHistorico("desfazer"); await esperar(); await esperar(); // fila[2]: shader do x, desfazer em voo
  assert.equal(h.fila[2].url, "/shaders/onda.fs");
  const pc = h.ctx.abrir("c.json"); await esperar();          // fila[3]: c
  h.fila[3].ok(resposta("nao lido", 404)); await pc;
  h.fila[2].ok(resposta("fonte")); await pd;
  h.fila[1].ok(resposta("fonte da onda")); await pb;
  assert.equal(h.ctx.ARQUIVO, "a.json");
  assert.equal(h.ctx.historico.desfazer.length, 1, "a entrada do desfazer continua na pilha");
  assert.equal(h.ctx.historico.refazer.length, 0, "nada foi para o refazer");
});

// Pendência (c): restaurarAbertura superado durante o restauro (abrir(d) termina antes) não escreve o motivo velho na barra.
test("P-c: abrir(d) que termina durante o restauro de c: a barra não volta ao erro de c", async () => {
  const h = comA(harness());
  h.ctx.efeito = JSON.parse(JSON_B_SHADER); h.ctx.efeito.id = "a"; // o a tem shader: o restauro dele espera o fetch
  const JSON_D = JSON.stringify({ id: "d", duration: 5, seed: 1, layers: [] });
  const pb = h.ctx.abrir("b.json"); await esperar();
  h.fila[0].ok(resposta(JSON_B_SHADER)); await esperar();     // fila[1]: shader de b, em voo
  const pc = h.ctx.abrir("c.json"); await esperar();          // fila[2]: c
  h.fila[2].ok(resposta("nao lido", 404)); await esperar();   // restauro do a: fila[3] = shader do a
  assert.equal(h.fila[3].url, "/shaders/onda.fs");
  const pd = h.ctx.abrir("d.json"); await esperar();          // fila[4]: d
  h.fila[4].ok(resposta(JSON_D)); await pd;
  assert.equal(erroDe(h), "");
  h.fila[3].ok(resposta("fonte")); await pc;
  assert.equal(erroDe(h), "", "o motivo do c superado não volta à barra"); // antes de pb: o fim do b limparia a barra
  h.fila[1].ok(resposta("fonte da onda")); await pb;
  assert.equal(h.ctx.efeito.id, "d");
  assert.equal(h.ctx.ARQUIVO, "d.json");
});

// Checker (P-b): sem abrir em voo, o abrir(c) que falha restaura o efeito de antes dele, que já é o desfeito (X): o desfazer
// valeu, então a pilha anda (o X sai do desfazer e o a vai para o refazer).
test("P-b2: desfazer em voo superado por abrir(c) 404 sem abrir anterior: o efeito fica no desfeito e a pilha anda", async () => {
  const h = comA(harness());
  const JSON_X = JSON.stringify({ id: "x", duration: 10, seed: 1, layers: [{ type: "shader", start: 0, shader: "onda" }] });
  h.ctx.empilharEstado(h.ctx.historico, JSON_X);
  const pd = h.ctx.andarHistorico("desfazer"); await esperar(); await esperar(); // fila[0]: shader do x, desfazer em voo
  assert.equal(h.fila[0].url, "/shaders/onda.fs");
  const pc = h.ctx.abrir("c.json"); await esperar();          // fila[1]: c
  h.fila[1].ok(resposta("nao lido", 404)); await pc;
  h.fila[0].ok(resposta("fonte")); await pd;
  assert.equal(h.ctx.efeito.id, "x", "o abrir que falhou voltou ao efeito desfeito");
  assert.equal(h.ctx.historico.desfazer.length, 0, "o X saiu do desfazer");
  assert.deepEqual(Array.from(h.ctx.historico.refazer, (t) => JSON.parse(t).id), ["a"], "o a foi para o refazer");
});

// LOW do G0e: abrir zera a seleção mesmo quando o efeito novo tem camadas bastantes para a de antes valer (a remontagem não a zera).
test("L1: abrir(b) com camadas: a seleção de antes (1) vira -1", async () => {
  const h = comA(harness());
  const FLASH = { type: "flash", start: 0, color: "#ffffff", intensity: 1, frames: 2 };
  const p = h.ctx.abrir("b.json"); await esperar();
  h.fila[0].ok(resposta(JSON.stringify({ id: "b", duration: 9, seed: 1, layers: [FLASH, FLASH, FLASH] }))); await p;
  assert.equal(h.ctx.efeito.layers.length, 3);
  assert.equal(h.ctx.selecionada, -1);
});

// LOW do G4+G5: o restauro de um abrir(c) que falha, recusado pelo runtime, remonta o painel no efeito restaurado (a).
test("L2: abrir(c) 404 sobre abrir(b) e o runtime recusa o a de volta: o painel é remontado no a", async () => {
  const h = comA(harness());
  const antes = h.ctx.efeito;
  h.recusar = (texto) => texto === SALVO_A;
  const pb = h.ctx.abrir("b.json"); await esperar();
  h.fila[0].ok(resposta(JSON_B_SHADER)); await esperar();     // fila[1]: shader de b, em voo
  const pc = h.ctx.abrir("c.json"); await esperar();
  h.fila[2].ok(resposta("nao lido", 404)); await pc;
  assert.equal(h.ctx.efeito, antes);
  assert.equal(h.ctx.efeitoDoPainel, antes, "o painel mostra o a, não fica no de antes (null) nem no b");
  h.fila[1].ok(resposta("fonte da onda")); await pb;
});

// LOW do checker (P-b2): um abrir que dá certo durante o desfazer em voo, com o mesmo conteúdo do desfeito, troca a pilha;
// o desfazer não pode andar a pilha nova (vazia).
test("L3: desfazer em voo e abrir(c) com o mesmo conteúdo dá certo: a pilha nova fica vazia", async () => {
  const h = comA(harness());
  h.ctx.limparHistorico = () => { h.limpezas++; h.limparReal(); };
  const JSON_X = JSON.stringify({ id: "x", duration: 10, seed: 1, layers: [{ type: "shader", start: 0, shader: "onda" }] });
  h.ctx.empilharEstado(h.ctx.historico, JSON_X);
  const pd = h.ctx.andarHistorico("desfazer"); await esperar(); await esperar(); // fila[0]: shader do x, desfazer em voo
  const pc = h.ctx.abrir("c.json"); await esperar();          // fila[1]: c
  h.fila[1].ok(resposta(JSON_X)); await esperar();            // fila[2]: shader do c
  h.fila[2].ok(resposta("fonte")); await pc;
  assert.equal(h.limpezas, 1);
  h.fila[0].ok(resposta("fonte")); await pd;
  assert.equal(h.ctx.historico.desfazer.length, 0);
  assert.equal(h.ctx.historico.refazer.length, 0, "o desfazer superado não empilha no refazer do c");
});

// M1: importarGodot() que dá certo, com um importado de duas camadas. listarEfeitos (antes e depois do irPara) recebe [].
async function importarDuasCamadas(h) {
  const FLASH = { type: "flash", start: 0, color: "#ffffff", intensity: 1, frames: 2 };
  const lista = { ok: true, status: 200, json: async () => [] };
  h.ctx.GodotImport = { importarTscn: () => ({ id: "imp", duration: 45, seed: 1, layers: [FLASH, FLASH] }) };
  h.ctx.Module.FS = { readFile: () => "" };
  const p = h.ctx.importarGodot("/sprites/demo/Prefabs/imp.tscn"); await esperar(); // fila[0]: listarEfeitos antes do irPara
  h.fila[0].ok(lista); await esperar();                                            // fila[1]: listarEfeitos depois de importar
  h.fila[1].ok(lista); await p;
  assert.equal(h.ctx.ARQUIVO, "imp.json", "o import deu certo");
  assert.equal(h.ctx.efeito.layers.length, 2, "o efeito é o importado");
}

// M1 (b): a seleção de antes (1) valeria no importado (duas camadas); mesmo assim vira -1.
test("M1-b: importarGodot() com a camada 1 selecionada: a seleção vira -1", async () => {
  const h = comA(harness());
  await importarDuasCamadas(h);
  assert.equal(h.ctx.selecionada, -1);
});

// M1 (c): o importado é efeito novo; com o limparHistorico real, a pilha do efeito de antes não fica para ele.
test("M1-c: importarGodot() com histórico não vazio: desfazer e refazer recomeçam vazios", async () => {
  const h = comA(harness());
  h.ctx.limparHistorico = h.limparReal;
  h.ctx.empilharEstado(h.ctx.historico, JSON_B);
  h.ctx.historico.refazer.push(JSON_C);
  await importarDuasCamadas(h);
  assert.equal(h.ctx.historico.desfazer.length, 0, "o desfazer recomeça vazio");
  assert.equal(h.ctx.historico.refazer.length, 0, "o refazer recomeça vazio");
});

test("T-N2-1: fechamento enfileirado da viva de a não empilha após a troca para b", async () => {
  const h = comA(harness());
  h.ctx.limparHistorico = h.limparReal;
  await h.ctx.editarLeve(() => { h.ctx.efeito.seed = 7; });
  h.ctx.filaDeEdicoes = esperar(); // libera o fechamento depois de b trocar o documento
  h.ctx.fecharNaFila();
  const pb = h.ctx.abrir("b.json");
  h.fila[0].ok(resposta(JSON_B_SHADER)); await h.ctx.filaDeEdicoes;
  assert.equal(h.ctx.ARQUIVO, "b.json");
  const durante = h.ctx.historico.desfazer.length;
  h.fila[1].ok(resposta("fonte da onda")); await pb;
  assert.deepEqual([durante, h.ctx.historico.desfazer.length], [0, 0], "pilha vazia durante e após abrir b");
});

test("T-N2-2: sucesso da abertura superada preserva emAbertura da mais nova", async () => {
  const h = comA(harness()), quadros = [];
  h.ctx.requestAnimationFrame = (cb) => quadros.push(cb);
  const pb = h.ctx.abrir("b.json");
  h.fila[0].ok(resposta(JSON_B)); await esperar();
  const pc = h.ctx.abrir("c.json");
  h.fila[1].ok(resposta(JSON_C)); await esperar();
  const emC = h.ctx.emAbertura; assert.equal(emC.minha, 2);
  quadros.shift()(); quadros.pop()(); await pb; // dois quadros de b; c segue em voo
  assert.equal(h.ctx.emAbertura, emC, "b não apaga o snapshot de c");
  quadros.shift()(); quadros.shift()(); await pc;
});
