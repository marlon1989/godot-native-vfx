// Correções A1 e A2 da fila de edições (web/fila.js), vistas pela timeline: a fila não fica rejeitada quando o fechamento
// da viva lança (A1), e uma mudança que lança volta ao efeito de antes, com o motivo na barra (A2).
// Harness como em test_fila_painel.js (mesmos arquivos e stubs); em arquivo próprio porque aquele está perto de 500 linhas.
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
    document: {
      getElementById: (id) => (elementos[id] ||= el()),
      createElement: () => ({ dataset: {}, filhos: [], append(...nos) { this.filhos.push(...nos); } }),
      querySelectorAll: () => [], addEventListener() {},
    },
    window: {}, EventSource: class {},
    Option: class { constructor(t, v) { this.textContent = t; this.value = v; } },
    Module: { ccall: (nome, _tipo, _tipos, args) => { h.chamadas.push({ nome, args }); return nome === "vfx_last_error" ? "" : 0; } },
  };
  vm.createContext(h.ctx);
  for (const f of ["efeito.js", "timeline.js", "carga_shaders.js", "edicao_viva.js", "historico.js", "fila.js", "abertura.js", "app.js", "painel.js"]) {
    vm.runInContext(fs.readFileSync(path.join(RAIZ, "web", f), "utf8"), h.ctx, { filename: f });
  }
  h.ctx.montarPainel = () => {};
  h.ctx.marcarCampo = () => {};
  h.ctx.montarTimeline = () => {};
  h.ctx.abrirSecoes = () => {};
  h.ctx.rolarAte = () => {};
  h.ctx.efeito = JSON.parse(texto);
  h.ctx.efeitoDoPainel = h.ctx.efeito;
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

// A1: o fechamento da viva lança na fila (uma vez). A fila não pode ficar rejeitada: a edição seguinte roda e conclui.
test("A1: fecharEdicaoViva que lança na fila não pula a edição seguinte", async () => {
  const h = harness(efeitoJson([FLASH]));
  const fechar = h.ctx.fecharEdicaoViva;
  let lancou = false;
  h.ctx.fecharEdicaoViva = function () {
    if (lancou) return fechar();
    lancou = true;
    throw new Error("falha injetada no fechamento");
  };
  h.ctx.ajustar(0, h.ctx.efeito.layers[0], "frames", 5);      // viva: a pausa agendaria o fechamento (fecharNaFila pelo timer)
  clearTimeout(h.ctx.fechamento);                             // o timer não é o assunto: o fechamento que ele faria roda agora, na fila
  h.ctx.fecharNaFila();                                       // lança na fila
  h.ctx.filaDeEdicoes.catch(() => {});                        // no HEAD a fila fica rejeitada: sem isso o erro vira "unhandled" e
                                                              // o teste cai antes da asserção (a edição pulada); no código novo não há erro
  const pe = h.ctx.editar(() => { h.ctx.efeito.duration = 77; }).catch((e) => e);
  await drenar(h);
  assert.equal(h.ctx.efeito.duration, 77, "a edição seguinte roda");
  assert.equal(ultimoCarregado(h).duration, 77, "o runtime recebe a duração nova");
  assert.equal(await pe, undefined, "a edição seguinte não rejeita");
});

// A2: a mudança lança depois de alterar o efeito. O efeito volta ao de antes, a barra mostra o motivo e a pilha fica como estava.
test("A2: mudança que lança depois de alterar o efeito volta ao de antes, mostra o motivo, e a edição seguinte roda", async () => {
  const h = harness(efeitoJson([FLASH]));
  const pe = h.ctx.editar(() => { h.ctx.efeito.layers.push(SHADER); throw new Error("falha na mudança"); }).catch((e) => e);
  await drenar(h);
  assert.equal(JSON.stringify(h.ctx.efeito), efeitoJson([FLASH]), "o efeito volta ao de antes, sem a camada da mudança");
  assert.equal(h.ctx.barraDeErro.textContent, "falha na mudança", "a barra mostra o motivo");
  assert.equal(h.ctx.historico.desfazer.length, 0, "a edição que falhou não entra na pilha");
  const pe2 = h.ctx.editar(() => { h.ctx.efeito.duration = 77; });
  await drenar(h);
  await pe2;
  assert.equal(h.ctx.efeito.duration, 77, "a edição seguinte roda");
  assert.equal(await pe, undefined, "a edição que falhou não rejeita");
});

// A2 (viva): editarLeve que lança depois de mexer na seed. A viva fica sem mudança líquida: a seed volta, nada entra na pilha
// e o fechamento que a pausa agenda não empilha o estado de antes.
test("A2 viva: editarLeve que lança depois de alterar a seed volta à seed de antes e não entra na pilha", async () => {
  const h = harness(efeitoJson([FLASH]));
  const pe = h.ctx.editarLeve(() => { h.ctx.efeito.seed = 9; throw new Error("falha na viva"); }).catch((e) => e);
  await new Promise((r) => setTimeout(r, PAUSA_VIVA + 50));   // a pausa passa: o fechamento da viva roda na fila
  await h.ctx.filaDeEdicoes;
  assert.equal(JSON.stringify(h.ctx.efeito), efeitoJson([FLASH]), "a seed volta à de antes");
  assert.equal(h.ctx.barraDeErro.textContent, "falha na viva", "a barra mostra o motivo");
  assert.equal(h.ctx.historico.desfazer.length, 0, "a viva sem mudança líquida não entra na pilha");
  assert.equal(await pe, undefined, "a viva que falhou não rejeita");
});

// Viva A em curso quando a mudança lança: a guarda não sobrescreve o pendente de A (sem ela, a entrada seed 1 se perde).
test("viva em curso quando uma mudança lança: a viva fecha com a seed de antes dela, e a mudança volta à seed da viva", async () => {
  const h = harness(efeitoJson([FLASH]));
  const pa = h.ctx.editarLeve(() => { h.ctx.efeito.seed = 5; });                                                       // passo 1: abre a viva A (pendente = seed 1)
  const pb = h.ctx.editarLeve(() => { h.ctx.efeito.seed = 9; throw new Error("falha na mudança"); }).catch((e) => e);  // passo 2: lança depois de mexer
  await pa;
  assert.equal(await pb, undefined, "a mudança que falhou não rejeita");
  await new Promise((r) => setTimeout(r, PAUSA_VIVA + 50));                                                            // passo 3: a pausa passa e a viva A fecha na fila
  await h.ctx.filaDeEdicoes;
  assert.equal(h.ctx.historico.desfazer.length, 1, "a viva A entra na pilha");
  assert.equal(JSON.parse(h.ctx.historico.desfazer[0]).seed, 1, "a entrada da viva A tem a seed de antes dela (1)");
  assert.equal(h.ctx.efeito.seed, 5, "a mudança que falhou volta à seed 5, que a viva A deixou");
  assert.equal(h.ctx.barraDeErro.textContent, "falha na mudança", "a barra mostra o motivo");
});

// G3: deslocar/remover mexem na selecionada junto com a edição; se a guarda ignora ou o runtime recusa, ela não sai do lugar.
test("G3 deslocar com edição que dá certo: a selecionada acompanha a camada movida", async () => {
  const h = harness(efeitoJson([SHADER, FLASH]));
  h.ctx.selecionada = 0;
  h.ctx.acoesDaTimeline.deslocar(0, 1);
  await drenar(h);
  assert.equal(h.ctx.efeito.layers[1].type, "shader", "a camada foi movida");
  assert.equal(h.ctx.selecionada, 1, "a selecionada acompanha a camada movida");
});

test("G3 deslocar com abrir em voo (a guarda ignora a edição): a selecionada não muda", async () => {
  const h = harness(efeitoJson([SHADER, FLASH]));
  h.ctx.selecionada = 0;
  h.ctx.efeitoDoPainel = {}; // o painel ainda é de outro efeito: mudar() não aplica
  h.ctx.acoesDaTimeline.deslocar(0, 1);
  await drenar(h);
  assert.equal(h.ctx.efeito.layers[0].type, "shader", "o efeito não mudou");
  assert.equal(h.ctx.selecionada, 0, "a seleção fica: a edição não foi aplicada");
});

test("G3 remover com o runtime recusando: a selecionada volta à camada de antes", async () => {
  const h = harness(efeitoJson([FLASH, SHADER]));
  h.ctx.selecionada = 1;
  const pe = h.ctx.acoesDaTimeline.remover(0);
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("", false)));   // a edição: o shader "onda" dá 404
  await esperar();
  h.fila.splice(0).forEach((p) => p.ok(resposta("fonte")));     // o restauro: "onda" carrega
  await h.ctx.filaDeEdicoes; // remover não retorna a promessa: espera a fila, com o restauro
  assert.equal(h.ctx.efeito.layers.length, 2, "o efeito de antes tem as duas camadas");
  assert.equal(h.ctx.selecionada, 1, "a seleção volta à camada de antes, não à que subiu de posição");
});

// G4: uma edição entra na fila com o efeito de a; antes da vez dela, um abrir(b) troca o efeito. Ela não pode mexer no b.
const JSON_B = (layers) => JSON.stringify({ id: "b", duration: 90, seed: 1, layers });
const carregouBMexido = (h) => h.chamadas.some((c) => c.nome === "vfx_load_json" && JSON.parse(c.args[0]).id === "b" && JSON.parse(c.args[0]).layers[0].start === 5);

test("G4-a: edição na fila quando um abrir(b) está em voo (parado no shader): o b não muda", async () => {
  const h = harness(efeitoJson([SHADER]));
  h.ctx.editar(() => { h.ctx.efeito.duration = 77; });          // edição 1: em voo, parada no shader do a
  await esperar();
  h.ctx.editar(() => { h.ctx.efeito.layers[0].start = 5; });    // edição 2: entra na fila (a guarda passa: o painel é do a)
  const pa = h.ctx.abrir("b.json");
  await esperar();
  h.fila.find((p) => p.url === "/vfx/b.json").ok(resposta(JSON_B([SHADER])));
  await drenar(h);
  await pa;
  assert.equal(h.ctx.efeito.id, "b");
  assert.equal(h.ctx.efeito.layers[0].start, 0, "a edição feita para o a não mexe no b");
  assert.ok(!carregouBMexido(h), "o runtime nunca recebe o b mexido");
  assert.equal(h.ctx.naoSalvo(), false, "o b aberto não fica marcado como não salvo");
});

test("G4-b: abrir(b) termina entre a entrada da edição na fila e a vez dela: a edição é descartada", async () => {
  const h = harness(efeitoJson([SHADER]));
  h.ctx.editar(() => { h.ctx.efeito.duration = 77; });          // edição 1: em voo, parada no shader do a
  await esperar();
  h.ctx.editar(() => { h.ctx.efeito.layers[0].start = 5; });    // edição 2: na fila
  const pa = h.ctx.abrir("b.json");
  await esperar();
  h.fila.find((p) => p.url === "/vfx/b.json").ok(resposta(JSON_B([FLASH]))); // b sem shader: o abrir termina sozinho
  await pa;
  assert.equal(h.ctx.emAbertura, null, "o abrir terminou antes da vez da edição 2");
  await drenar(h);
  assert.equal(h.ctx.efeito.id, "b");
  assert.equal(h.ctx.efeito.layers[0].start, 0, "a edição feita para o a não mexe no b");
  assert.ok(!carregouBMexido(h), "o runtime nunca recebe o b mexido");
  assert.equal(h.ctx.naoSalvo(), false, "o b aberto não fica marcado como não salvo");
});

// not_against do G4: o desfazer troca o efeito (irPara), mas uma edição feita depois dele na fila continua valendo.
test("G4-c: edição na fila atrás de um desfazer continua valendo", async () => {
  const h = harness(efeitoJson([FLASH]));
  await h.ctx.editar(() => { h.ctx.efeito.duration = 77; });
  const pd = h.ctx.andarHistorico("desfazer");
  const pe = h.ctx.editar(() => { h.ctx.efeito.seed = 9; });
  await drenar(h);
  await pd; await pe;
  assert.equal(h.ctx.efeito.duration, 60, "o desfazer voltou à duração de antes");
  assert.equal(h.ctx.efeito.seed, 9, "a edição seguinte valeu sobre o efeito desfeito");
  assert.equal(ultimoCarregado(h).seed, 9);
});

// F3, F4: a fila de edições com documentos que trocam no meio (novo, abrir). O JSON de /vfx/ é a lista de arquivos.
const listaDe = (nomes) => ({ ok: true, status: 200, json: async () => nomes, text: async () => JSON.stringify(nomes) });
const naFila = (h, url) => h.fila.filter((p) => p.url === url).at(-1);

test("F3: edição enfileirada antes de novo() não muta o efeito novo", async () => {
  const h = harness(efeitoJson([SHADER]));
  h.ctx.confirm = () => true;
  h.ctx.prompt = () => "novo1";
  h.ctx.editar(() => { h.ctx.efeito.duration = 77; });        // E0: em voo, parada no shader do a
  await esperar();
  h.ctx.editar(() => { h.ctx.efeito.duration = 99; });        // E1: na fila, atrás de E0
  const pn = h.ctx.novo(); await esperar();                   // novo: pede a lista de efeitos
  naFila(h, "/vfx/").ok(listaDe(["a.json"])); await esperar();
  naFila(h, "/vfx/").ok(listaDe(["a.json", "novo1.json"])); await pn;
  assert.equal(h.ctx.ARQUIVO, "novo1.json", "o novo está aberto");
  h.fila.find((p) => p.url === "/shaders/onda.fs").ok(resposta("fonte")); // E0 termina depois do novo
  await drenar(h);
  assert.notEqual(h.ctx.efeito.duration, 99, "E1 (de antes do novo) não muta o novo");
  assert.notEqual(ultimoCarregado(h).duration, 99, "o runtime não recebe o novo mexido");
});

test("F4-a: edição em voo que dá certo depois de abrir(b) concluir não empilha o estado de a no histórico de b", async () => {
  const h = harness(efeitoJson([SHADER]));
  h.ctx.editar(() => { h.ctx.efeito.duration = 77; });        // E1: em voo, parada no shader do a
  await esperar();
  const pa = h.ctx.abrir("b.json"); await esperar();          // b sem camadas: conclui sem shader
  h.fila.find((p) => p.url === "/vfx/b.json").ok(resposta(JSON_B([])));
  await pa;
  await drenar(h);                                            // E1 termina depois de b
  assert.equal(h.ctx.efeito.id, "b");
  assert.equal(h.ctx.historico.desfazer.length, 0, "a entrada do a não cai na pilha do b");
});

test("F4-b: edição em voo que falha depois de abrir(b) concluir não volta a a por cima de b", async () => {
  const h = harness(efeitoJson([SHADER]));
  // o runtime recusa só a 2ª carga (a da edição, depois de b): a falha vem do runtime com b já no lugar
  let cargas = 0;
  const ccall = h.ctx.Module.ccall;
  h.ctx.Module.ccall = (nome, tipo, tipos, args) => {
    if (nome === "vfx_load_json" && ++cargas === 2) { h.chamadas.push({ nome, args }); return 1; }
    if (nome === "vfx_last_error" && cargas === 2) return "recusado pelo runtime";
    return ccall(nome, tipo, tipos, args);
  };
  h.ctx.editar(() => { h.ctx.efeito.duration = 77; });        // E1: em voo, parada no shader do a
  await esperar();
  const pa = h.ctx.abrir("b.json"); await esperar();
  h.fila.find((p) => p.url === "/vfx/b.json").ok(resposta(JSON_B([])));
  await pa;
  h.fila.find((p) => p.url === "/shaders/onda.fs").ok(resposta("fonte"));
  await drenar(h);
  assert.equal(h.ctx.efeito.id, "b", "a edição que falhou não põe a por cima de b");
  assert.equal(h.ctx.ARQUIVO, "b.json");
});

// Respostas de /vfx/ (a lista de efeitos) na ordem em que chegam: uma por chamada; a última repete.
async function responderVfx(h, listas) {
  for (let i = 0; i < 10; i++) {
    await esperar();
    const p = h.fila.find((q) => q.url === "/vfx/" && !q.feito);
    if (p) { p.feito = true; p.ok(listaDe(listas.length > 1 ? listas.shift() : listas[0])); }
  }
}

test("F3b: novo() zera emAbertura: um abrir(b) em voo não deixa o estado de antes no novo", async () => {
  const h = harness(efeitoJson([SHADER]));
  h.ctx.confirm = () => true;
  h.ctx.prompt = () => "novo1";
  const pa = h.ctx.abrir("b.json"); await esperar();
  h.fila.find((p) => p.url === "/vfx/b.json").ok(resposta(JSON_B([SHADER])));
  await esperar();
  assert.notEqual(h.ctx.emAbertura, null, "b está em voo (no shader)");
  const pn = h.ctx.novo();
  await responderVfx(h, [["a.json"], ["a.json", "novo1.json"]]);
  await pn;
  assert.equal(h.ctx.ARQUIVO, "novo1.json");
  assert.equal(h.ctx.emAbertura, null, "novo() solta o abrir superado");
  h.fila.find((p) => p.url === "/shaders/onda.fs").ok(resposta("fonte"));
  await pa;
  assert.equal(h.ctx.ARQUIVO, "novo1.json", "o abrir superado não restaura nada");
});

test("F3c: importarGodot faz as edições enfileiradas antes do import não valerem no efeito importado", async () => {
  const h = harness(efeitoJson([SHADER]));
  h.ctx.confirm = () => true;
  h.ctx.Module.FS = { readFile: () => "" };
  h.ctx.GodotImport = { importarTscn: () => ({ id: "x", duration: 10, seed: 1, layers: [] }) };
  h.ctx.editar(() => { h.ctx.efeito.duration = 77; });     // E_s: em voo, parada no shader do a
  await esperar();
  h.ctx.editar(() => { h.ctx.efeito.duration = 99; });     // E1: na fila, atrás de E_s
  const pi = h.ctx.importarGodot("/sprites/demo/x.tscn");
  await responderVfx(h, [["a.json"], ["a.json", "x.json"]]);
  await pi;
  assert.equal(h.ctx.ARQUIVO, "x.json");
  h.fila.find((p) => p.url === "/shaders/onda.fs").ok(resposta("fonte")); // E_s termina depois do import
  await drenar(h);
  assert.notEqual(h.ctx.efeito.duration, 99, "E1 (de antes do import) não muta o importado");
  assert.equal(h.ctx.ARQUIVO, "x.json");
});

function acionarInput(controle, valor) {
  controle.value = valor;
  controle.oninput();
}

function chamadasDe(h, nome) {
  return h.chamadas.filter((c) => c.nome === nome);
}

test("T-P1-1: slider de camada removida não chega ao runtime nem ao restauro", async () => {
  const camadas = [FLASH, { ...FLASH, frames: 8 }, SHADER];
  const h = harness(efeitoJson(camadas));
  const camada = h.ctx.efeito.layers[0];
  const campo = h.ctx.parametro(0, camada, { path: "frames", min: 1, max: 30, step: 1, def: 2 });
  h.ctx.acoesDaTimeline.remover(0);
  await esperar();
  assert.equal(h.fila[0].url, "/shaders/onda.fs");
  assert.equal(h.ctx.efeito.layers[0].frames, 8, "o índice antigo agora pertence à outra camada");
  acionarInput(campo.filhos[1].filhos[0], "5");
  const pendente = h.ctx.pendente;
  h.fila.shift().ok(resposta("", false)); // falha da remoção, seguida de restauro bem-sucedido
  await drenar(h);
  h.ctx.fecharEdicaoViva();
  assert.equal(chamadasDe(h, "vfx_set_param").length, 0, "o slider defasado não escreve no runtime");
  assert.equal(pendente, null);
  assert.equal(camada.frames, 2, "o objeto removido ficou intacto");
  assert.deepEqual(ultimoCarregado(h).layers, camadas, "a carga de restauro não reaplica o slider");
  assert.equal(JSON.stringify(h.ctx.efeito), efeitoJson(camadas));
  assert.equal(h.ctx.historico.desfazer.length, 0);
});

test("T-P1-2: seletor de cor de uniform não grava no índice antigo após reordenação", async () => {
  const camadas = [SHADER, { ...SHADER, start: 10 }];
  const h = harness(efeitoJson(camadas));
  const camada = h.ctx.efeito.layers[0];
  const campo = h.ctx.controleUniform(0, camada, { type: "color", name: "u_cor" });
  h.ctx.acoesDaTimeline.deslocar(0, 1);
  await esperar();
  assert.equal(h.fila[0].url, "/shaders/onda.fs");
  assert.equal(h.ctx.efeito.layers[1], camada, "a camada capturada mudou de índice");
  acionarInput(campo.filhos[1], "#ff0000");
  const pendente = h.ctx.pendente;
  await drenar(h);
  h.ctx.fecharEdicaoViva();
  assert.equal(chamadasDe(h, "vfx_set_uniform").length, 0, "o seletor defasado não escreve no runtime");
  assert.equal(pendente, null);
  assert.deepEqual(ultimoCarregado(h).layers, [camadas[1], camadas[0]], "só a ordem muda no JSON carregado");
  assert.equal(JSON.stringify(h.ctx.efeito), efeitoJson([camadas[1], camadas[0]]));
  assert.equal(h.ctx.historico.desfazer.length, 1, "só a reordenação entra no histórico");
});

test("T-P1-3: trocar shader invalida o slider de uniform antigo e libera o novo", async () => {
  const h = harness(efeitoJson([SHADER]));
  h.ctx.shaders = ["onda", "outra"];
  const camada = h.ctx.efeito.layers[0], anotacao = { type: "range", name: "u_k", min: 0, max: 1 };
  const slider = () => h.ctx.controleUniform(0, camada, anotacao).filhos[1].filhos[0];
  const antigo = slider();
  let novo;
  h.ctx.montarPainel = () => { novo = slider(); };
  const campos = h.ctx.document.createElement("div");
  h.ctx.camposEstruturais(camada, campos);
  const seletor = campos.filhos[1].filhos[1];
  seletor.value = "outra";
  seletor.onchange();
  await esperar();
  assert.equal(h.fila[0].url, "/shaders/outra.fs");
  assert.equal(h.ctx.efeito.layers[0], camada, "a troca conserva a identidade da camada");
  acionarInput(antigo, "0.5");
  const pendente = h.ctx.pendente;
  await drenar(h);
  const antesDoNovo = chamadasDe(h, "vfx_set_uniform").length;
  acionarInput(novo, "0.75");
  h.ctx.fecharEdicaoViva();
  assert.equal(antesDoNovo, 0, "o uniform do shader antigo não chega ao runtime");
  assert.equal(pendente, null);
  assert.deepEqual(ultimoCarregado(h).layers[0], { ...SHADER, shader: "outra" });
  assert.equal(chamadasDe(h, "vfx_set_uniform").length, 1, "o slider novo escreve uma vez");
  assert.equal(camada.uniforms.u_k, 0.75);
});
