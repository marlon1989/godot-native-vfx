const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");
const Paradas = require("../web/paradas.js");
const { curvaEm } = require("../web/curva.js");
const { gradienteEm, paraRgba, deRgba } = require("../web/gradiente.js");

function perto(got, want, tol, what) {
  assert.ok(Math.abs(got - want) <= tol, what + ": esperado " + want + ", obtido " + got);
}

test("curva: linear entre pontos, valor fixo fora das pontas", () => {
  const descida = [[0, 1], [1, 0]];
  perto(curvaEm(descida, 0), 1, 1e-9, "t=0");
  perto(curvaEm(descida, 1), 0, 1e-9, "t=1");
  perto(curvaEm(descida, 1 / 3), 2 / 3, 1e-9, "t=1/3");
  const meio = [[0.25, 1], [0.75, 0.5]];
  perto(curvaEm(meio, 0), 1, 1e-9, "antes do 1o ponto");
  perto(curvaEm(meio, 1), 0.5, 1e-9, "depois do último ponto");
  perto(curvaEm(meio, 32 / 63), 0.742063, 1e-6, "meio do trecho");
  perto(curvaEm([[0.5, 2]], 0), 2, 1e-9, "1 ponto: início");
  perto(curvaEm([[0.5, 2]], 1), 2, 1e-9, "1 ponto: fim");
  perto(curvaEm([[0, 1], [0.5, 3], [1, 0]], 0.25), 2, 1e-9, "3 pontos, 1o trecho");
  perto(curvaEm([[0, 1], [0.5, 3], [1, 0]], 0.75), 1.5, 1e-9, "3 pontos, 2o trecho");
});

test("gradiente: interpola por canal e arredonda como o parser", () => {
  const rampa = [[0, "#ff000000"], [1, "#ff0000ff"]];
  assert.deepEqual(gradienteEm(rampa, 0), [255, 0, 0, 0]);
  assert.deepEqual(gradienteEm(rampa, 1), [255, 0, 0, 255]);
  assert.deepEqual(gradienteEm(rampa, 1 / 3), [255, 0, 0, 85]);
  assert.deepEqual(gradienteEm([[0, "#000000"], [1, "#ffffff"]], 0.5), [128, 128, 128, 255]);
  assert.deepEqual(gradienteEm([[0.5, "#102030"]], 0.9), [16, 32, 48, 255]);
});

test("gradiente: hex com e sem alfa", () => {
  assert.deepEqual(paraRgba("#fff6c0"), [255, 246, 192, 255]);
  assert.deepEqual(paraRgba("#ff6a0000"), [255, 106, 0, 0]);
  assert.equal(deRgba([255, 246, 192, 255]), "#fff6c0");
  assert.equal(deRgba([255, 106, 0, 0]), "#ff6a0000");
  assert.equal(deRgba([1, 2, 3, 15]), "#0102030f");
});

test("paradas: adicionar mantém a ordem, recusa t repetido e passa de 16", () => {
  const p = [[0, 1], [1, 0]];
  assert.deepEqual(Paradas.adicionar(p, 0.5, 0.25), [[0, 1], [0.5, 0.25], [1, 0]]);
  assert.deepEqual(p, [[0, 1], [1, 0]], "não muda o original");
  assert.deepEqual(Paradas.adicionar(p, 0, 9), p, "t repetido");
  assert.deepEqual(Paradas.adicionar(p, -4, 9), p, "t < 0 vira 0, que já existe");
  assert.deepEqual(Paradas.adicionar(p, 0.1234, 7)[1], [0.123, 7], "t com 3 casas");
  let cheia = [[0, 0]];
  for (let k = 1; k <= 20; k++) cheia = Paradas.adicionar(cheia, k / 100, k);
  assert.equal(cheia.length, 16);
});

test("paradas: mover mantém t crescente dentro de [0,1]", () => {
  const p = [[0, 1], [0.5, 0.5], [1, 0]];
  assert.deepEqual(Paradas.mover(p, 1, 0.25, 0.8), [[0, 1], [0.25, 0.8], [1, 0]]);
  assert.deepEqual(Paradas.mover(p, 1, 9, 0.5)[1], [0.999, 0.5], "preso antes do próximo");
  assert.deepEqual(Paradas.mover(p, 1, -9, 0.5)[1], [0.001, 0.5], "preso depois do anterior");
  assert.deepEqual(Paradas.mover(p, 0, -9, 3)[0], [0, 3]);
  assert.deepEqual(Paradas.mover(p, 2, 9, 3)[2], [1, 3]);
  const colados = [[0.5, 1], [0.501, 2], [0.502, 3]];
  assert.deepEqual(Paradas.mover(colados, 1, 0.9, 5)[1], [0.501, 5], "sem espaço: t não muda");
  assert.deepEqual(p[1], [0.5, 0.5], "não muda o original");
});

test("paradas: remover nunca deixa a lista vazia", () => {
  const p = [[0, 1], [0.5, 0.5], [1, 0]];
  assert.deepEqual(Paradas.remover(p, 1), [[0, 1], [1, 0]]);
  assert.deepEqual(Paradas.remover([[0.3, 4]], 0), [[0.3, 4]]);
  assert.equal(p.length, 3);
});

function noUniforme(tag) {
  const filhos = [];
  return {
    tagName: tag.toUpperCase(), dataset: {}, filhos, value: "",
    append(...itens) { itens.forEach((it) => { if (it && typeof it === "object") filhos.push(it); }); },
    appendChild(it) { filhos.push(it); return it; },
  };
}

function painelUniforms(camada, anotacoes) {
  const ctx = vm.createContext({
    document: { createElement: noUniforme, getElementById: () => ({}), querySelectorAll: () => [] },
    elemento: (tag, classe, texto) => Object.assign(noUniforme(tag), { className: classe, textContent: texto }),
    efeito: { layers: [camada] }, efeitoDoPainel: null,
    Module: { ccall: (nome) => (nome === "vfx_shader_uniforms_json" ? JSON.stringify(anotacoes) : "") },
    erroDoRuntime: () => "", mostrar() {}, antesDaEdicaoViva() {}, guardarViva() {}, atualizarMarcador() {},
  });
  for (const f of ["painel.js", "painel_uniforms.js"]) {
    vm.runInContext(fs.readFileSync(path.join(__dirname, "..", "web", f), "utf8"), ctx, { filename: f });
  }
  return ctx;
}

test("DESC-012: controlesShader omite uniforms eliminados pelo driver (active === false)", () => {
  const camada = { type: "shader", start: 0, shader: "parcial", uniforms: { u_used: 2, u_dead: 0.5 } };
  const anotacoes = [
    { name: "u_used", type: "float", min: 0, max: 5 },
    { name: "u_dead", type: "float", min: 0, max: 1, active: false },
    { name: "u_tint", type: "color", active: true },
    { name: "u_dead_col", type: "color", active: false },
  ];
  const ctx = painelUniforms(camada, anotacoes);
  const campos = noUniforme("div");
  ctx.controlesShader(0, camada, campos);
  assert.deepEqual(campos.filhos.map((el) => el.dataset.campo), ["u_used", "u_tint"]);
});
