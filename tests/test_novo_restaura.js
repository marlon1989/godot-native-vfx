const test = require("node:test");
const assert = require("node:assert/strict");
const { canonico } = require("../web/efeito.js");
const { esperar, resposta, harness } = require("./vm_harness.js");

const FLASH = (start) => ({ type: "flash", start, color: "#ffffff", intensity: 1, frames: 12 });
const BASE = JSON.stringify({ id: "a", duration: 60, seed: 1, layers: [FLASH(0), FLASH(5)] });
const RECUSA = "camada 0: tipo desconhecido";
const recusarNovo = (texto) => JSON.parse(texto).id === "novo" ? RECUSA : "";

function comNovo(t, shaders) {
  const h = harness(t, BASE, { listagem: '["a.json"]', shaders });
  h.ctx.efeitoDoPainel = h.ctx.efeito;
  h.ctx.selecionada = 1;
  h.ctx.confirm = () => true;
  h.ctx.prompt = () => "novo";
  return h;
}

test("novo() recusado pelo runtime: efeito, ARQUIVO, salvo e selecionada voltam aos de antes, e o motivo aparece", async (t) => {
  const h = comNovo(t), antes = h.ctx.efeito;
  h.erroDaCarga = recusarNovo;
  await h.ctx.novo();
  assert.strictEqual(h.ctx.efeito, antes, "o efeito é o de antes (o mesmo objeto)");
  assert.equal(h.ctx.ARQUIVO, "a.json", "o ARQUIVO é o de antes");
  assert.equal(h.ctx.salvo, canonico(BASE), "o salvo é o de antes");
  assert.equal(h.ctx.selecionada, 1, "a camada selecionada volta");
  assert.equal(h.ctx.document.getElementById("erroTexto").textContent, RECUSA, "a barra mostra o motivo do runtime");
});

test("novo() recusado: efeitoDoPainel continua no efeito de antes e uma edição depois disso ainda aplica", async (t) => {
  const h = comNovo(t), antes = h.ctx.efeito;
  h.erroDaCarga = recusarNovo;
  await h.ctx.novo();
  assert.strictEqual(h.ctx.efeitoDoPainel, antes, "o painel continua no efeito de antes");
  await h.ctx.editar(() => { h.ctx.efeito.duration = 99; });
  assert.equal(h.ctx.efeito.duration, 99, "a edição foi aplicada ao objeto");
  assert.equal(JSON.parse(h.carregados.at(-1)).duration, 99, "e foi ao runtime");
});

test("novo() com o aplicar que lança (shader 404): não rejeita, volta ao estado de antes e mostra o motivo", async (t) => {
  const h = comNovo(t), antes = h.ctx.efeito;
  h.ctx.carregarShaders = async function () {
    if (h.ctx.efeito.id === "novo") throw new Error("shaders/onda.fs: HTTP 404");
  };
  await h.ctx.novo();
  assert.strictEqual(h.ctx.efeito, antes, "o efeito é o de antes");
  assert.equal(h.ctx.ARQUIVO, "a.json", "o ARQUIVO não ficou no novo.json");
  assert.equal(h.ctx.salvo, canonico(BASE), "o salvo é o de antes");
  assert.equal(h.ctx.document.getElementById("erroTexto").textContent, "shaders/onda.fs: HTTP 404", "a barra mostra o motivo");
  assert.equal(h.carregados.some((t) => JSON.parse(t).id === "novo"), false, "o efeito novo nunca chegou ao runtime");
});

test("novo() aceito: ARQUIVO é o novo, o salvo fica vazio e o histórico recomeça", async (t) => {
  const h = comNovo(t);
  h.ctx.empilharEstado(h.ctx.historico, BASE);
  await h.ctx.novo();
  assert.equal(h.ctx.efeito.id, "novo");
  assert.equal(h.ctx.ARQUIVO, "novo.json");
  assert.equal(h.ctx.salvo, "");
  assert.equal(h.ctx.historico.desfazer.length, 0, "o histórico recomeça vazio");
});

test("novo() recusado com abrir(b) em voo: volta ao a de antes do abrir, não a b.json", async (t) => {
  const h = comNovo(t, ["/shaders/onda.fs"]), antes = h.ctx.efeito;
  h.erroDaCarga = recusarNovo;
  const B = JSON.stringify({ id: "b", duration: 9, seed: 1, layers: [{ type: "shader", start: 0, shader: "onda" }] });
  const pb = h.ctx.abrir("b.json"); await esperar();
  h.fila[0].ok(resposta(B)); await esperar();
  await h.ctx.novo();
  assert.strictEqual(h.ctx.efeito, antes, "o efeito é o a de antes do abrir");
  assert.equal(h.ctx.ARQUIVO, "a.json");
  assert.equal(h.ctx.salvo, canonico(BASE));
  assert.equal(h.ctx.emAbertura, null);
  h.fila[1].ok(resposta("fonte")); await pb;
  assert.equal(h.ctx.ARQUIVO, "a.json", "o abrir superado termina sem mudar nada");
});

test("novo() recusado e o runtime recusa também o efeito de antes: o painel é remontado no efeito restaurado", async (t) => {
  const h = comNovo(t), antes = h.ctx.efeito;
  let montagens = 0;
  h.ctx.montarPainel = () => { montagens++; };
  h.erroDaCarga = () => RECUSA;
  await h.ctx.novo();
  assert.strictEqual(h.ctx.efeito, antes);
  assert.equal(montagens, 1, "uma remontagem (o restauro não chegou ao aplicar completo)");
  assert.equal(h.ctx.document.getElementById("erroTexto").textContent, RECUSA);
});
