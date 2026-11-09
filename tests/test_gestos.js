// Lote C (M4), movido de test_low_c.js para ele caber no limite de 500 linhas: pointercancel nos arrastos de curva e gradiente.
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const RAIZ = path.join(__dirname, "..");

// --- costura: pointercancel no arrasto de curva e de gradiente (web/curva.js, web/gradiente.js). Canvas de mentira:
// cada desenho vai para cv.desenhos; o último quadro é o que o usuário vê.
const evento = (x, y) => ({ clientX: x, clientY: y, button: 0, pointerId: 1 });
const ultimoQuadro = (cv, k) => cv.desenhos.slice(-k);
const centrosCurva = (cv, k) => ultimoQuadro(cv, k).map((d) => d.slice(0, 2));
const marcadores = (cv, k) => ultimoQuadro(cv, k).map((d) => d[0] + 3); // fillRect(x - 3, ...) do marcador

function elementoDeMentira(tag) {
  if (tag !== "canvas") return { append(...filhos) { this.filhos = filhos; } };
  const cv = { desenhos: [], style: {}, setPointerCapture() {},
    getBoundingClientRect() { return { left: 0, top: 0, width: this.width, height: this.height }; } };
  const g = { fillStyle: "", strokeStyle: "", beginPath() {}, lineTo() {}, stroke() {}, fill() {} };
  g.fillRect = (x, y, w, h) => cv.desenhos.push([x, y, w, h]);
  g.arc = (x, y) => cv.desenhos.push([x, y]);
  cv.getContext = () => g;
  return cv;
}

function editoresDeCanvas() {
  const ctx = { document: { createElement: elementoDeMentira } };
  vm.createContext(ctx);
  for (const f of ["paradas.js", "curva.js", "gradiente.js"]) {
    vm.runInContext(fs.readFileSync(path.join(RAIZ, "web", f), "utf8"), ctx, { filename: f });
  }
  return ctx;
}

test("curva: pointercancel no arrasto de um ponto novo zera o arrasto, tira o ponto criado e não chama aoMudar", () => {
  const chamadas = [], ctx = editoresDeCanvas();
  const cv = ctx.montarCurva([[0, 0.5], [1, 0.5]], (p) => chamadas.push(p));
  assert.equal(typeof cv.onpointercancel, "function", "a curva ouve pointercancel");
  cv.onpointerdown(evento(120, 45));   // t=0.5, v=1: cria um ponto
  cv.onpointermove(evento(144, 22.5)); // arrasta o ponto novo para t=0.6, v=1.5
  assert.deepEqual(centrosCurva(cv, 3), [[0, 67.5], [144, 22.5], [240, 67.5]], "antes do cancel, o ponto está arrastado");
  cv.onpointercancel(evento(144, 22.5));
  assert.deepEqual(centrosCurva(cv, 2), [[0, 67.5], [240, 67.5]], "o ponto criado some e os pontos voltam aos de antes");
  cv.onpointermove(evento(60, 45));    // sem arrasto ativo: mover não mexe em nada
  cv.onpointerup(evento(60, 45));      // nem soltar chama aoMudar
  assert.deepEqual(centrosCurva(cv, 2), [[0, 67.5], [240, 67.5]]);
  assert.deepEqual(chamadas, [], "pointercancel não chama aoMudar");
});

test("curva: pointercancel sem arrasto ativo não muda pontos, não redesenha e não chama aoMudar", () => {
  const chamadas = [], ctx = editoresDeCanvas();
  const cv = ctx.montarCurva([[0, 0.5], [1, 0.5]], (p) => chamadas.push(p));
  const antes = cv.desenhos.length;
  cv.onpointercancel(evento(120, 45));
  assert.equal(cv.desenhos.length, antes, "nada foi redesenhado");
  assert.deepEqual(centrosCurva(cv, 2), [[0, 67.5], [240, 67.5]]);
  assert.deepEqual(chamadas, []);
});

test("gradiente: pointercancel no arrasto de uma parada nova zera o arrasto, tira a parada criada e não chama aoMudar", () => {
  const chamadas = [], ctx = editoresDeCanvas();
  const raiz = ctx.montarGradiente([[0, "#000000"], [1, "#ffffff"]], (p) => chamadas.push(p));
  const cv = raiz.filhos[0];
  assert.equal(typeof cv.onpointercancel, "function", "o gradiente ouve pointercancel");
  cv.onpointerdown(evento(120, 4)); // barra (y < 16), t=0.5: cria uma parada
  cv.onpointermove(evento(144, 4)); // arrasta a parada nova para t=0.6
  assert.equal(ultimoQuadro(cv, 3).filter((d) => d[2] === 6).length, 3, "antes do cancel, há três marcadores");
  assert.equal(raiz.filhos[1].value, "#808080", "antes do cancel, os controles mostram a parada criada");
  cv.onpointercancel(evento(144, 4));
  assert.deepEqual(marcadores(cv, 2), [0, 239], "a parada criada some e as paradas voltam às de antes");
  assert.equal(raiz.filhos[1].value, "#000000", "cor: volta à da parada que estava selecionada antes do pointerdown");
  assert.equal(raiz.filhos[2].value, 255, "alfa: volta ao da parada selecionada antes do pointerdown");
  cv.onpointermove(evento(60, 4));
  cv.onpointerup(evento(60, 4));
  assert.deepEqual(marcadores(cv, 2), [0, 239]);
  assert.deepEqual(chamadas, [], "pointercancel não chama aoMudar");
  raiz.filhos[1].value = "#ff0000"; // o usuário escolhe outra cor: vale para a parada 0, não para a criada
  raiz.filhos[1].oninput();
  // JSON: os arrays de paradas vêm do contexto vm (outro realm), e deepStrictEqual compara protótipos.
  assert.equal(JSON.stringify(chamadas), '[[[0,"#ff0000"],[1,"#ffffff"]]]', "a troca de cor atinge a parada selecionada de antes");
});

test("gradiente: pointercancel sem arrasto ativo não muda marcadores, não redesenha e não chama aoMudar", () => {
  const chamadas = [], ctx = editoresDeCanvas();
  const cv = ctx.montarGradiente([[0, "#000000"], [1, "#ffffff"]], (p) => chamadas.push(p)).filhos[0];
  const antes = cv.desenhos.length;
  cv.onpointercancel(evento(120, 4));
  assert.equal(cv.desenhos.length, antes, "nada foi redesenhado");
  assert.deepEqual(marcadores(cv, 2), [0, 239]);
  assert.deepEqual(chamadas, []);
});

test("gradiente: clique na barra com 16 paradas (o máximo) não adiciona, não lança e mantém a parada escolhida", () => {
  const chamadas = [], ctx = editoresDeCanvas();
  const p = Array.from({ length: 16 }, (_, i) => [i / 15, "#ffffff"]); // marcadores a cada 16 px; o raio é 7
  const raiz = ctx.montarGradiente(p, (q) => chamadas.push(q));
  const cv = raiz.filhos[0];
  assert.doesNotThrow(() => cv.onpointerdown(evento(8, 5)), "clique entre dois marcadores, na barra");
  cv.onpointermove(evento(20, 5));
  cv.onpointerup(evento(20, 5));
  assert.equal(marcadores(cv, 16).length, 16);
  assert.deepEqual(chamadas, [], "nada mudou: aoMudar não é chamado");
});
