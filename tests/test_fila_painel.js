// Fila de mudar() (fila.js) vista pela timeline: a camada adicionada fica selecionada mesmo com edição em voo antes dela.
// Contexto vm como em test_low_c.js; o fetch dos shaders é respondido aqui (drenar), na ordem em que chega.
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const RAIZ = path.join(__dirname, "..");
const esperar = () => new Promise((r) => setImmediate(r));
const resposta = (texto, ok = true) => ({ ok, status: ok ? 200 : 404, text: async () => texto });
const efeitoJson = (layers = []) => JSON.stringify({ id: "a", duration: 60, seed: 1, layers });
const SHADER = { type: "shader", start: 0, shader: "onda" };
const FLASH = { type: "flash", start: 0, frames: 2 };
const PAUSA_VIVA = 400; // PAUSA_DA_EDICAO_VIVA de edicao_viva.js
const ultimoCarregado = (h) => JSON.parse(h.chamadas.filter((c) => c.nome === "vfx_load_json").at(-1).args[0]);

function harness(texto) {
  const h = { fila: [], chamadas: [] }, elementos = {};
  const el = () => ({ style: {}, options: [], hidden: false, value: "", textContent: "", append(o) { this.options.push(o); } });
  h.ctx = {
    setTimeout, clearTimeout, requestAnimationFrame: (cb) => cb(),
    fetch: (url) => new Promise((ok) => h.fila.push({ url, ok })),
    document: { getElementById: (id) => (elementos[id] ||= el()), querySelectorAll: () => [], addEventListener() {} },
    window: {}, EventSource: class {},
    Option: class { constructor(t, v) { this.textContent = t; this.value = v; } },
    Module: { ccall: (nome, _tipo, _tipos, args) => { h.chamadas.push({ nome, args }); return nome === "vfx_last_error" ? "" : 0; } },
  };
  vm.createContext(h.ctx);
  for (const f of ["efeito.js", "timeline.js", "carga_shaders.js", "edicao_viva.js", "historico.js", "fila.js", "abertura.js", "app.js", "painel.js"]) {
    vm.runInContext(fs.readFileSync(path.join(RAIZ, "web", f), "utf8"), h.ctx, { filename: f });
  }
  h.ctx.montarPainel = () => {}; // o painel é carregado (ajustar e enviarUniform), mas não desenha: as seções não entram aqui
  h.ctx.marcarCampo = () => {};
  h.ctx.montarTimeline = () => {};
  h.ctx.abrirSecoes = () => {};
  h.ctx.rolarAte = () => {};
  h.ctx.efeito = JSON.parse(texto);
  h.ctx.efeitoDoPainel = h.ctx.efeito; // o painel foi montado para o efeito inicial (aplicar(true) faz isso)
  h.ctx.salvo = "";
  h.ctx.ARQUIVO = "a.json";
  return h;
}

// Espera a fila de edições andar até o fim, respondendo cada fetch de shader com um fonte qualquer.
async function drenar(h) {
  for (let i = 0; i < 20; i++) {
    await esperar();
    h.fila.splice(0).forEach((p) => p.ok(resposta("fonte")));
  }
  await h.ctx.filaDeEdicoes;
}

test("adicionar: com uma edição em voo antes dela na fila, a camada nova é a selecionada", async () => {
  const h = harness(efeitoJson());
  h.ctx.editar(() => { h.ctx.efeito.layers.push(SHADER); }); // A: o shader espera o fetch
  await esperar();
  h.ctx.acoesDaTimeline.adicionar("flash");                  // B entra na fila atrás de A
  await drenar(h);
  assert.equal(h.ctx.efeito.layers.length, 2, "A e B estão no efeito");
  assert.equal(h.ctx.efeito.layers[1].type, "flash", "a camada nova é a de B");
  assert.equal(h.ctx.selecionada, 1, "a selecionada é a camada nova, não a de antes");
});

test("adicionar numa timeline vazia: a única camada fica selecionada", async () => {
  const h = harness(efeitoJson());
  h.ctx.acoesDaTimeline.adicionar("flash");
  await drenar(h);
  assert.equal(h.ctx.efeito.layers.length, 1);
  assert.equal(h.ctx.selecionada, 0);
});

// Viva (ajustar) em voo de uma edição estrutural que falha: o objeto volta ao de antes, mas a viva é do usuário e fica.
test("viva em voo de uma edição estrutural que falha: fica no objeto, no runtime e fora da entrada do desfazer", async () => {
  const h = harness(efeitoJson([FLASH]));
  h.ctx.editar(() => { h.ctx.efeito.layers.push(SHADER); }); // A: o shader espera o fetch
  await esperar();
  h.ctx.ajustar(0, h.ctx.efeito.layers[0], "frames", 5);     // viva em voo, sobre o objeto que A já mudou
  await new Promise((r) => setTimeout(r, PAUSA_VIVA + 50));  // a pausa da viva passa com A ainda em voo
  h.fila.splice(0).forEach((p) => p.ok(resposta("", false))); // A falha (404 do shader)
  await h.ctx.filaDeEdicoes;
  assert.equal(h.ctx.efeito.layers.length, 1, "o shader que falhou sai do objeto");
  assert.equal(h.ctx.efeito.layers[0].frames, 5, "a viva fica no objeto");
  assert.equal(ultimoCarregado(h).layers[0].frames, 5, "o runtime recebeu o mesmo estado");
  const entrada = JSON.parse(h.ctx.historico.desfazer.at(-1)); // antes do desfazer: se a entrada guarda A, o desfazer pediria o shader
  assert.equal(entrada.layers.length, 1, "a entrada do desfazer não tem a camada que falhou");
  assert.equal(entrada.layers[0].frames, 2, "a entrada é o estado de antes da viva");
  await h.ctx.andarHistorico("desfazer");
  assert.equal(h.ctx.efeito.layers[0].frames, 2, "desfazer volta ao estado de antes da viva");
});

// Mesma sequência, com A dando certo: a pilha é antes de A e depois de A (a viva fica de fora). No HEAD o fechamento
// pela pausa roda com A ainda em voo e empilha o estado de A antes do próprio A (ordem trocada).
test("viva em voo de uma edição estrutural que dá certo: a pilha é antes de A e depois de A, sem duplicar", async () => {
  const h = harness(efeitoJson([FLASH]));
  h.ctx.editar(() => { h.ctx.efeito.layers.push(SHADER); });
  await esperar();
  h.ctx.ajustar(0, h.ctx.efeito.layers[0], "frames", 5);
  await new Promise((r) => setTimeout(r, PAUSA_VIVA + 50));
  h.fila.splice(0).forEach((p) => p.ok(resposta("fonte")));
  await h.ctx.filaDeEdicoes;
  const pilha = Array.from(h.ctx.historico.desfazer, (t) => JSON.parse(t));
  assert.deepEqual(pilha.map((e) => [e.layers.length, e.layers[0].frames]), [[1, 2], [2, 2]], "antes de A, depois de A (a viva fica de fora)");
  assert.equal(h.ctx.efeito.layers[0].frames, 5, "o efeito atual tem a viva");
});

// Viva antes de A e viva em voo de A, que falha: o estado de A não entra na pilha, e o desfazer seguinte volta à viva
// de antes sem buscar o shader de A (que deu 404).
test("viva antes e em voo de uma edição estrutural que falha: a pilha não tem o estado de A e o desfazer não fica preso", async () => {
  const h = harness(efeitoJson([FLASH]));
  const pedidos = [], buscar = h.ctx.fetch;
  h.ctx.fetch = (url) => { pedidos.push(url); return buscar(url); };
  h.ctx.ajustar(0, h.ctx.efeito.layers[0], "frames", 3);       // viva pendente antes de A (estado de antes: frames 2)
  h.ctx.editar(() => { h.ctx.efeito.layers.push(SHADER); });   // A: fecha a viva (frames 2 vai à pilha) e espera o shader
  await esperar();
  h.ctx.ajustar(0, h.ctx.efeito.layers[0], "frames", 5);       // viva em voo, sobre o objeto que A já mudou
  await new Promise((r) => setTimeout(r, PAUSA_VIVA + 50));    // a pausa passa com A ainda em voo
  h.fila.splice(0).forEach((p) => p.ok(resposta("", false)));  // A falha (404 do shader)
  await h.ctx.filaDeEdicoes;
  const pilha = Array.from(h.ctx.historico.desfazer, (t) => JSON.parse(t));
  assert.equal(pilha.some((e) => e.layers.length === 2), false, "o estado de A não entra na pilha");
  assert.deepEqual(pilha.map((e) => e.layers[0].frames), [2, 3], "antes da viva de 3 e antes da viva de 5");
  const pedidosAntes = pedidos.length;
  const desfazer = h.ctx.andarHistorico("desfazer");
  await drenar(h);
  await desfazer;
  assert.equal(h.ctx.efeito.layers.length, 1, "o desfazer não traz a camada que falhou");
  assert.equal(h.ctx.efeito.layers[0].frames, 3, "o desfazer volta à viva de 3");
  assert.deepEqual(pedidos.slice(pedidosAntes), [], "o desfazer não busca o shader de A");
});

// Aviso de degradação ativo (alvo float incompleto): vfx_last_error devolve a recusa, se houver, senão o aviso.
// Recusa falsa: set_param e set_uniform com valor negativo. Sem recusa, o runtime limpa a mensagem, como o C.
const AVISO = "cadeia linear sem float completo: desenha em 8 bits";
function comAviso(h) {
  let recusa = "";
  h.ctx.Module.ccall = (nome, _tipo, _tipos, args) => {
    if (nome === "vfx_last_error") return recusa || AVISO;
    if (nome === "vfx_set_param") recusa = args[2] < 0 ? `set_param(${args[0]}, "${args[1]}"): valor fora de faixa` : "";
    if (nome === "vfx_set_uniform") {
      const v = new Float32Array(new Uint8Array(args[2]).buffer)[0];
      recusa = v < 0 ? `set_uniform(${args[0]}, "${args[1]}"): valor fora de faixa` : "";
    }
    return 0;
  };
}

test("painel com aviso de degradação: set_param aceito muda o objeto e o aviso fica na barra", () => {
  const h = harness(efeitoJson([FLASH]));
  comAviso(h);
  h.ctx.ajustar(0, h.ctx.efeito.layers[0], "frames", 5);
  assert.equal(h.ctx.efeito.layers[0].frames, 5, "o objeto acompanha o runtime");
  assert.equal(h.ctx.barraDeErro.textContent, AVISO, "o aviso continua na barra");
});

test("painel com aviso de degradação: set_param recusado não muda o objeto, mesmo repetido", () => {
  const h = harness(efeitoJson([FLASH]));
  comAviso(h);
  h.ctx.ajustar(0, h.ctx.efeito.layers[0], "frames", -1);
  h.ctx.ajustar(0, h.ctx.efeito.layers[0], "frames", -1);   // mesma mensagem da vez anterior: ainda é recusa
  assert.equal(h.ctx.efeito.layers[0].frames, 2, "a recusa não entra no objeto");
  assert.match(h.ctx.barraDeErro.textContent, /fora de faixa/, "a barra mostra a recusa");
});

test("painel com aviso de degradação: set_uniform aceito muda o objeto e o aviso fica na barra", () => {
  const h = harness(efeitoJson([SHADER]));
  comAviso(h);
  h.ctx.enviarUniform(0, "u_k", [0.5]);
  assert.equal(h.ctx.efeito.layers[0].uniforms.u_k, 0.5, "o objeto acompanha o runtime");
  assert.equal(h.ctx.barraDeErro.textContent, AVISO, "o aviso continua na barra");
});

test("painel com aviso de degradação: set_uniform recusado não muda o objeto, mesmo repetido", () => {
  const h = harness(efeitoJson([SHADER]));
  comAviso(h);
  h.ctx.enviarUniform(0, "u_k", [-1]);
  h.ctx.enviarUniform(0, "u_k", [-1]);
  assert.equal(h.ctx.efeito.layers[0].uniforms, undefined, "a recusa não entra no objeto");
  assert.match(h.ctx.barraDeErro.textContent, /fora de faixa/, "a barra mostra a recusa");
});

test("painel com aviso de degradação: depois de uma recusa, a aceita volta a mostrar só o aviso", () => {
  const h = harness(efeitoJson([FLASH]));
  comAviso(h);
  h.ctx.ajustar(0, h.ctx.efeito.layers[0], "frames", -1);   // recusa
  h.ctx.ajustar(0, h.ctx.efeito.layers[0], "frames", 5);    // aceita: a recusa sai da barra
  assert.equal(h.ctx.efeito.layers[0].frames, 5);
  assert.equal(h.ctx.barraDeErro.textContent, AVISO, "sem a recusa, só o aviso");
  h.ctx.ajustar(0, h.ctx.efeito.layers[0], "frames", -1);   // nova recusa: o objeto fica no 5
  assert.equal(h.ctx.efeito.layers[0].frames, 5, "a recusa seguinte não muda o objeto");
});

// Painel defasado: um abrir(b) em voo já trocou `efeito`, e o painel ainda mostra a (efeitoDoPainel). Nesse meio-tempo
// as edições do painel não valem para b, e a viva de a não entra na pilha nem cancela o abrir.
const B_COM_SHADER = efeitoJson([SHADER]);
const BDOIS = efeitoJson([SHADER, FLASH]);

// abrir(nome) em voo, parado no fetch do shader de b. Devolve { abertura }: a promessa do abrir (não é `return` direto,
// que a faria esperar o abrir dentro de abrirPreso).
async function abrirPreso(h, nome, texto) {
  const abertura = h.ctx.abrir(nome);
  await esperar();                                  // fetch de /vfx/<nome>
  h.fila.splice(0).forEach((p) => p.ok(resposta(texto)));
  await esperar();                                  // o aplicar do abrir pede o shader e fica nele
  return { abertura };
}

// Responde os fetches pendentes (shader ok, ou 404) e espera o abrir terminar.
async function liberar(h, p, ok = true) {
  h.fila.splice(0).forEach((f) => f.ok(ok ? resposta("fonte") : resposta("", false)));
  await p.abertura;
}

// C1: viva sem mudança antes do abrir: o desfazer não empilha nada e não cancela o abrir.
test("C1 painel defasado: viva sem mudança antes do abrir(b) não entra na pilha, e o desfazer não cancela o abrir", async () => {
  const h = harness(efeitoJson());
  h.ctx.antesDaEdicaoViva();                        // viva sem mudança: o slider foi e voltou
  const p = await abrirPreso(h, "b.json", B_COM_SHADER);
  await h.ctx.andarHistorico("desfazer");
  assert.equal(h.ctx.historico.desfazer.length, 0, "nenhuma entrada na pilha de desfazer");
  assert.equal(h.ctx.historico.refazer.length, 0, "o desfazer não tem o que desfazer");
  await liberar(h, p);
  assert.equal(h.ctx.ARQUIVO, "b.json", "o abrir termina");
  assert.equal(JSON.stringify(h.ctx.efeito), B_COM_SHADER, "o efeito é b");
});

// C2: a pausa da viva passa com b já no efeito; o abrir falha e volta a a sem nada na pilha.
test("C2 painel defasado: viva sem mudança, abrir(b) em voo e a pausa passa: o abrir que falha volta a a com a pilha vazia", async () => {
  const h = harness(efeitoJson([FLASH]));
  h.ctx.antesDaEdicaoViva();
  const p = await abrirPreso(h, "b.json", B_COM_SHADER);
  await new Promise((r) => setTimeout(r, PAUSA_VIVA + 50));   // o fechamento da viva roda com b no efeito
  await liberar(h, p, false);                                  // o shader de b dá 404
  assert.equal(JSON.stringify(h.ctx.efeito), efeitoJson([FLASH]), "volta a a");
  assert.equal(h.ctx.ARQUIVO, "a.json");
  assert.equal(h.ctx.historico.desfazer.length, 0, "a viva sem mudança não entrou na pilha");
});

// C3 (guarda): a viva de seed fica pendente e entra na pilha pelo desfazer, que volta a a com a seed de antes.
test("C3 painel defasado (guarda): viva na seed antes do abrir(b) entra na pilha, e o desfazer volta a a com a seed antiga", async () => {
  const h = harness(efeitoJson([FLASH]));
  await h.ctx.editarLeve(() => { h.ctx.efeito.seed = 2; });   // viva de a: a seed muda, ainda pendente
  const p = await abrirPreso(h, "b.json", B_COM_SHADER);
  await h.ctx.andarHistorico("desfazer");
  assert.equal(JSON.stringify(h.ctx.efeito), efeitoJson([FLASH]), "volta a a com a seed de antes");
  assert.equal(h.ctx.ARQUIVO, "a.json", "o desfazer supera o abrir");
  assert.equal(JSON.parse(h.ctx.historico.refazer.at(-1)).seed, 2, "refazer tem a com a seed nova");
  await liberar(h, p);
});

test("T-N2-3: Desfazer recupera a viva de a depois de remontar b, com a abertura ainda em voo", async () => {
  const h = harness(efeitoJson([FLASH]));
  await h.ctx.editarLeve(() => { h.ctx.efeito.seed = 2; });
  const p = await abrirPreso(h, "b.json", B_COM_SHADER);
  const doisQuadros = h.ctx.doisQuadros;
  let concluirB;
  h.ctx.doisQuadros = () => new Promise((ok) => { concluirB = ok; });
  h.fila.shift().ok(resposta("fonte")); await esperar();
  assert.equal(h.ctx.efeitoDoPainel, h.ctx.efeito, "o painel já mostra b");
  assert.equal(h.ctx.ARQUIVO, "b.json");
  assert.ok(h.ctx.emAbertura, "a abertura ainda não terminou");
  h.ctx.doisQuadros = doisQuadros;
  await h.ctx.andarHistorico("desfazer");
  concluirB(); await p.abertura;
  assert.equal(h.ctx.ARQUIVO, "a.json", "o desfazer supera o abrir");
  assert.equal(JSON.stringify(h.ctx.efeito), efeitoJson([FLASH]), "a volta com a seed anterior à viva");
  assert.equal(JSON.parse(h.ctx.historico.refazer.at(-1)).seed, 2, "refazer tem a com a seed nova");
});

// C4: ajustar numa camada de a com o abrir(b) em voo não chega ao runtime e não muda a nem b.
test("C4 painel defasado: ajustar numa camada de a com o abrir(b) em voo não chega ao runtime e não muda a nem b", async () => {
  const h = harness(efeitoJson([FLASH]));
  const camadaDeA = h.ctx.efeito.layers[0];
  const p = await abrirPreso(h, "b.json", B_COM_SHADER);
  h.ctx.ajustar(0, camadaDeA, "frames", 5);
  assert.equal(h.chamadas.filter((c) => c.nome === "vfx_set_param").length, 0, "o runtime não recebe o parâmetro");
  assert.equal(h.ctx.pendente, null, "não há viva pendente");
  assert.equal(camadaDeA.frames, 2, "a não muda");
  assert.equal(JSON.stringify(h.ctx.efeito), B_COM_SHADER, "b não muda");
  await liberar(h, p);
});

// C5: enviarUniform numa camada de a com o abrir(b) em voo não manda o uniform e não muda b.
test("C5 painel defasado: enviarUniform numa camada de a com o abrir(b) em voo não manda o uniform e não muda b", async () => {
  const h = harness(efeitoJson([SHADER]));
  const p = await abrirPreso(h, "b.json", B_COM_SHADER);
  h.ctx.enviarUniform(0, "u_k", [0.5]);
  assert.equal(h.chamadas.filter((c) => c.nome === "vfx_set_uniform").length, 0, "o runtime não recebe o uniform");
  assert.equal(h.ctx.efeito.layers[0].uniforms, undefined, "b não ganha o uniform");
  assert.equal(h.ctx.pendente, null, "não há viva pendente");
  await liberar(h, p);
});

// C6: seed (editarLeve) e duração (editar), como o painel as faz, com o abrir(b) em voo: b intacto, sem carga, pilha vazia.
test("C6 painel defasado: seed (editarLeve) e duração (editar) do painel não mexem em b, não carregam nem entram na pilha", async () => {
  const h = harness(efeitoJson([FLASH]));
  const p = await abrirPreso(h, "b.json", B_COM_SHADER);
  const cargas = () => h.chamadas.filter((c) => c.nome === "vfx_load_json").length;
  const antes = cargas();
  h.ctx.editarLeve(() => { h.ctx.efeito.seed = 9; });
  h.ctx.editar(() => { h.ctx.efeito.duration = 90; });
  await esperar();
  assert.equal(JSON.stringify(h.ctx.efeito), B_COM_SHADER, "b intacto");
  assert.equal(cargas(), antes, "nenhum vfx_load_json a mais");
  assert.equal(h.ctx.historico.desfazer.length, 0, "pilha vazia");
  await liberar(h, p);
});

// C7 (guarda): com o abrir de b terminado, as edições do painel valem para b.
test("C7 guarda: depois de um abrir(b) que termina, ajustar, enviarUniform e editar valem para b", async () => {
  const h = harness(efeitoJson([FLASH]));
  const p = await abrirPreso(h, "b.json", BDOIS);
  await liberar(h, p);
  h.ctx.ajustar(1, h.ctx.efeito.layers[1], "frames", 5);
  h.ctx.enviarUniform(0, "u_k", [0.5]);
  const pe = h.ctx.editar(() => { h.ctx.efeito.duration = 90; });
  await drenar(h);
  await pe;
  assert.equal(h.ctx.efeito.layers[1].frames, 5, "ajustar muda b");
  assert.equal(h.ctx.efeito.layers[0].uniforms.u_k, 0.5, "enviarUniform muda b");
  assert.equal(h.ctx.efeito.duration, 90, "editar muda b");
});

// C7 (guarda): com o abrir de b que falhou, as edições do painel valem para a.
test("C7 guarda: depois de um abrir(b) que falha, ajustar, enviarUniform e editar valem para a", async () => {
  const h = harness(efeitoJson([SHADER, FLASH]));
  const p = await abrirPreso(h, "b.json", B_COM_SHADER);
  await liberar(h, p, false);
  h.ctx.ajustar(1, h.ctx.efeito.layers[1], "frames", 5);
  h.ctx.enviarUniform(0, "u_k", [0.5]);
  const pe = h.ctx.editar(() => { h.ctx.efeito.duration = 90; });
  await drenar(h);
  await pe;
  assert.equal(h.ctx.efeito.layers[1].frames, 5, "ajustar muda a");
  assert.equal(h.ctx.efeito.layers[0].uniforms.u_k, 0.5, "enviarUniform muda a");
  assert.equal(h.ctx.efeito.duration, 90, "editar muda a");
});

// C8: a edição estrutural falha e o restauro também (o shader de antes dá 404 no restauro). Com o servidor de volta,
// editar(duration) tem que valer para o efeito de antes: a guarda não pode ignorar as edições do painel.
test("C8 restauro que falha: depois de uma edição estrutural e do seu restauro que falham, editar(duration) vale de novo", async () => {
  const h = harness(efeitoJson([SHADER]));
  const pe = h.ctx.editar(() => { h.ctx.efeito.layers[0].shader = "quebrado"; });
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("", false)));   // a edição: o shader "quebrado" dá 404
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("", false)));   // o restauro: o shader "onda" dá 404 também
  await pe;
  const pe2 = h.ctx.editar(() => { h.ctx.efeito.duration = 77; });   // o servidor voltou
  await drenar(h);
  await pe2;
  assert.equal(h.ctx.efeito.duration, 77, "editar muda o efeito de antes");
  assert.equal(ultimoCarregado(h).duration, 77, "o runtime recebe a duração nova");
});

// C9: desfazer para um efeito cujo shader dá 404, e o restauro (de volta ao atual) também. Com o servidor de volta,
// editar(duration) tem que valer para o efeito atual.
test("C9 restauro do desfazer que falha: com o desfazer e o restauro em 404, editar(duration) vale de novo", async () => {
  const h = harness(efeitoJson([SHADER]));
  const pe = h.ctx.editar(() => { h.ctx.efeito.layers[0].shader = "quebrado"; });
  await drenar(h);
  await pe;                                                       // a pilha tem "onda"
  const d = h.ctx.andarHistorico("desfazer");
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("", false)));   // o desfazer: o shader "onda" dá 404
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("", false)));   // o restauro: o shader "quebrado" dá 404 também
  await d;
  assert.equal(h.ctx.efeito.layers[0].shader, "quebrado", "o desfazer não passou");
  const pe2 = h.ctx.editar(() => { h.ctx.efeito.duration = 77; });   // o servidor voltou
  await drenar(h);
  await pe2;
  assert.equal(h.ctx.efeito.duration, 77, "editar muda o efeito atual");
  assert.equal(ultimoCarregado(h).duration, 77, "o runtime recebe a duração nova");
});

// Spies de montarPainel e montarTimeline (no lugar do no-op): cada montarPainel guarda o efeito e a camada 0, que o painel captura.
function espiarPainel(h) {
  h.painel = [];
  h.timeline = [];
  h.ctx.montarPainel = () => { h.painel.push({ efeito: h.ctx.efeito, camada0: h.ctx.efeito.layers[0] }); };
  h.ctx.montarTimeline = (efeito) => { h.timeline.push(efeito); };
}

// Edição que falha (o shader "quebrado" dá 404) e cujo restauro também falha (o "onda" dá 404), como em C8.
// O painel do efeito inicial fica registrado, como o abrir o deixaria: o restauro tem que refazê-lo.
async function restauroQueFalha(h) {
  espiarPainel(h);
  h.ctx.montarPainel();
  h.ctx.montarTimeline(h.ctx.efeito);
  const pe = h.ctx.editar(() => { h.ctx.efeito.layers[0].shader = "quebrado"; });
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("", false)));   // a edição: o shader "quebrado" dá 404
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("", false)));   // o restauro: o shader "onda" dá 404 também
  await pe;
}

// C1: o último painel e a última timeline são os do efeito restaurado (o do antes não fica para trás).
test("C1 restauro que falha: depois de uma edição estrutural e do seu restauro que falham, o painel e a timeline são do efeito restaurado", async () => {
  const h = harness(efeitoJson([SHADER]));
  await restauroQueFalha(h);
  assert.strictEqual(h.painel.at(-1).efeito, h.ctx.efeito, "o último montarPainel é do efeito restaurado");
  assert.strictEqual(h.timeline.at(-1), h.ctx.efeito, "a última montarTimeline é do efeito restaurado");
});

// C2: o desfazer que falha e o restauro que falha deixam o painel no efeito atual.
test("C2 restauro do desfazer que falha: depois do desfazer e do restauro em 404, o último painel e a última timeline são do efeito atual", async () => {
  const h = harness(efeitoJson([SHADER]));
  espiarPainel(h);
  const pe = h.ctx.editar(() => { h.ctx.efeito.layers[0].shader = "quebrado"; });
  await drenar(h);
  await pe;                                                      // a pilha tem "onda"
  const d = h.ctx.andarHistorico("desfazer");
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("", false)));   // o desfazer: o shader "onda" dá 404
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("", false)));   // o restauro: o shader "quebrado" dá 404 também
  await d;
  assert.equal(h.ctx.efeito.layers[0].shader, "quebrado", "o desfazer não passou");
  assert.strictEqual(h.painel.at(-1).efeito, h.ctx.efeito, "o último montarPainel é do efeito atual");
  assert.strictEqual(h.timeline.at(-1), h.ctx.efeito, "a última montarTimeline é do efeito atual");
});

// C3: a camada que o painel refeito captura é a do efeito restaurado: ajustar nela muda o efeito e a viva entra na pilha.
test("C3 restauro que falha: a camada que o painel refeito captura é a do efeito restaurado, e a viva dela entra na pilha", async () => {
  const h = harness(efeitoJson([SHADER]));
  await restauroQueFalha(h);
  const camada = h.painel.at(-1).camada0;
  h.ctx.ajustar(0, camada, "start", 7);
  assert.equal(h.ctx.efeito.layers[0].start, 7, "a edição muda o efeito atual");
  await new Promise((r) => setTimeout(r, PAUSA_VIVA + 50));
  await h.ctx.filaDeEdicoes;
  assert.equal(h.ctx.historico.desfazer.length, 1, "a viva entra na pilha");
  const desfazer = h.ctx.andarHistorico("desfazer");
  await drenar(h);
  await desfazer;
  assert.equal(h.ctx.efeito.layers[0].start, 0, "o desfazer volta ao start de antes");
});

// C4: a selecionada que sai da faixa com a edição que falha (adicionar seleciona a camada nova) fica válida no restauro.
test("C4 restauro que falha: a selecionada que sai da faixa do efeito restaurado fica válida", async () => {
  const h = harness(efeitoJson([SHADER]));
  espiarPainel(h);
  h.ctx.selecionada = 5; // fora da faixa já antes da edição: o restauro devolve 5 e o clamp de remontarPainel leva a -1
  const pe = h.ctx.editar(() => { h.ctx.efeito.layers.push(FLASH); h.ctx.efeito.layers[0].shader = "quebrado"; h.ctx.selecionada = 1; });
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("", false)));   // a edição: o shader "quebrado" dá 404
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("", false)));   // o restauro: o shader "onda" dá 404 também
  await pe;
  assert.equal(h.ctx.efeito.layers.length, 1, "o restaurado tem uma camada");
  assert.equal(h.ctx.selecionada, -1, "a selecionada que sai da faixa não fica apontando para o vazio");
});

// C5: a edição que falha e cujo restauro dá certo remonta o painel e a timeline uma vez só (a do aplicar de restauro).
test("C5 restauro que dá certo: depois da edição em 404 e do restauro em 200, o painel e a timeline são remontados exatamente uma vez", async () => {
  const h = harness(efeitoJson([SHADER]));
  espiarPainel(h);
  const pe = h.ctx.editar(() => { h.ctx.efeito.layers[0].shader = "quebrado"; });
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("", false)));    // a edição: o shader "quebrado" dá 404
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("fonte")));      // o restauro: o shader "onda" dá certo
  await pe;
  assert.equal(h.chamadas.filter((c) => c.nome === "vfx_load_json").length, 1, "o restauro chegou ao runtime"); // a edição em 404 não carrega
  assert.equal(h.painel.length, 1, "um montarPainel só");
  assert.equal(h.timeline.length, 1, "uma montarTimeline só");
  assert.strictEqual(h.painel.at(-1).efeito, h.ctx.efeito, "o painel é do efeito restaurado");
});

// C6: o desfazer que falha e cujo restauro dá certo também remonta uma vez só (irPara), e o painel é do efeito atual.
test("C6 restauro do desfazer que dá certo: depois do desfazer em 404 e do restauro em 200, o painel e a timeline são remontados exatamente uma vez", async () => {
  const h = harness(efeitoJson([SHADER]));
  espiarPainel(h);
  const pe = h.ctx.editar(() => { h.ctx.efeito.layers[0].shader = "quebrado"; });
  await drenar(h);
  await pe;                                                      // a pilha tem "onda"
  h.painel.length = 0;
  h.timeline.length = 0;
  const cargas = h.chamadas.filter((c) => c.nome === "vfx_load_json").length;
  const d = h.ctx.andarHistorico("desfazer");
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("", false)));    // o desfazer: o shader "onda" dá 404
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("fonte")));      // o restauro: o shader "quebrado" dá certo
  await d;
  assert.equal(h.ctx.efeito.layers[0].shader, "quebrado", "o desfazer não passou");
  assert.equal(h.chamadas.filter((c) => c.nome === "vfx_load_json").length, cargas + 1, "o restauro chegou ao runtime");
  assert.equal(h.painel.length, 1, "um montarPainel só durante o desfazer");
  assert.equal(h.timeline.length, 1, "uma montarTimeline só durante o desfazer");
  assert.strictEqual(h.painel.at(-1).efeito, h.ctx.efeito, "o painel é do efeito atual");
});
