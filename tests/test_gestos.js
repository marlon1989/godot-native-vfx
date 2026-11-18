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
const menu = (x, y) => ({ ...evento(x, y), preventDefault() {} }); // contextmenu: o handler chama preventDefault
const ultimoQuadro = (cv, k) => cv.desenhos.slice(-k);
const centrosCurva = (cv, k) => ultimoQuadro(cv, k).map((d) => d.slice(0, 2));
const marcadores = (cv, k) => ultimoQuadro(cv, k).map((d) => d[0] + 3); // fillRect(x - 3, ...) do marcador

function elementoDeMentira(tag) {
  if (tag !== "canvas") return { append(...filhos) { this.filhos = filhos; }, setAttribute() {} };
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

test("curva: contextmenu no meio do arrasto do último ponto confirma o arrasto e a remoção, uma vez", () => {
  const chamadas = [], ctx = editoresDeCanvas();
  const cv = ctx.montarCurva([[0, 0.5], [1, 0.5]], (p) => chamadas.push(p));
  cv.onpointerdown(evento(240, 67.5)); // pega o último ponto (t=1, v=0.5)
  cv.onpointermove(evento(228, 45));   // arrasta para t=0.95, v=1
  cv.oncontextmenu(menu(0, 67.5));     // apaga o primeiro ponto no meio do arrasto
  assert.deepEqual(centrosCurva(cv, 1), [[228, 45]], "o ponto arrastado fica na posição arrastada");
  assert.equal(JSON.stringify(chamadas), '[[[0.95,1]]]', "aoMudar uma vez, com o arrasto e a remoção");
  assert.doesNotThrow(() => cv.onpointermove(evento(60, 10)), "mover depois da confirmação não lança");
  assert.deepEqual(centrosCurva(cv, 1), [[228, 45]], "mover depois da confirmação não mexe no ponto");
  cv.onpointercancel(evento(60, 10));
  cv.onpointerup(evento(60, 10));
  assert.deepEqual(centrosCurva(cv, 1), [[228, 45]], "cancel e up não mudam o desenho");
  assert.equal(chamadas.length, 1, "cancel e up não chamam aoMudar de novo");
});

test("gradiente: contextmenu no meio do arrasto da última parada confirma o arrasto e a remoção, uma vez", () => {
  const chamadas = [], ctx = editoresDeCanvas();
  const raiz = ctx.montarGradiente([[0, "#000000"], [1, "#ffffff"]], (p) => chamadas.push(p));
  const cv = raiz.filhos[0];
  cv.onpointerdown(evento(240, 4)); // pega a última parada (t=1)
  cv.onpointermove(evento(180, 4)); // arrasta para t=0.75
  cv.oncontextmenu(menu(0, 4));     // apaga a primeira parada no meio do arrasto
  assert.deepEqual(marcadores(cv, 1), [179.25], "a parada arrastada fica na posição arrastada");
  assert.equal(raiz.filhos[1].value, "#ffffff", "sel válido: os controles mostram a parada que sobrou");
  assert.equal(JSON.stringify(chamadas), '[[[0.75,"#ffffff"]]]', "aoMudar uma vez, com o arrasto e a remoção");
  assert.doesNotThrow(() => cv.onpointermove(evento(60, 4)), "mover depois da confirmação não lança");
  assert.deepEqual(marcadores(cv, 1), [179.25], "mover depois da confirmação não mexe na parada");
  cv.onpointercancel(evento(60, 4));
  cv.onpointerup(evento(60, 4));
  assert.deepEqual(marcadores(cv, 1), [179.25], "cancel e up não mudam o desenho");
  assert.equal(chamadas.length, 1, "cancel e up não chamam aoMudar de novo");
});

test("gradiente: apagar uma parada anterior mantém a cor selecionada", () => {
  const raiz = editoresDeCanvas().montarGradiente([[0, "#000000"], [0.25, "#ff0000"], [0.5, "#00ff00"], [1, "#ffffff"]], () => {});
  raiz.filhos[0].onpointerdown(evento(120, 4)); raiz.filhos[0].oncontextmenu(menu(0, 4));
  assert.equal(raiz.filhos[1].value, "#00ff00");
});

test("gradiente: a troca de cor no meio do arrasto confirma o arrasto com a cor nova, uma vez", () => {
  const chamadas = [], ctx = editoresDeCanvas();
  const raiz = ctx.montarGradiente([[0, "#000000"], [1, "#ffffff"]], (p) => chamadas.push(p));
  const cv = raiz.filhos[0];
  cv.onpointerdown(evento(0, 4));   // pega a primeira parada (t=0)
  cv.onpointermove(evento(60, 4));  // arrasta para t=0.25
  raiz.filhos[1].value = "#ff0000"; // o usuário escolhe outra cor no meio do arrasto
  raiz.filhos[1].oninput();
  assert.equal(JSON.stringify(chamadas), '[[[0.25,"#ff0000"],[1,"#ffffff"]]]', "aoMudar com a cor nova na posição arrastada");
  assert.deepEqual(marcadores(cv, 2), [59.75, 239], "o marcador segue na posição arrastada");
  cv.onpointercancel(evento(60, 4));
  assert.equal(raiz.filhos[1].value, "#ff0000", "cancel não desfaz a cor");
  assert.deepEqual(marcadores(cv, 2), [59.75, 239], "cancel não desfaz o arrasto");
  cv.onpointerup(evento(60, 4));
  assert.equal(chamadas.length, 1, "pointerup não chama aoMudar de novo");
});

test("curva: segundo ponteiro não sobrescreve o arrasto: o pointerdown, o move e o up dele são ignorados", () => {
  const chamadas = [], ctx = editoresDeCanvas();
  const cv = ctx.montarCurva([[0, 0.5], [1, 0.5]], (p) => chamadas.push(p));
  const outro = (x, y) => ({ ...evento(x, y), pointerId: 2 });
  cv.onpointerdown(evento(240, 67.5)); // id 1 pega o último ponto
  cv.onpointermove(evento(228, 45));   // id 1 arrasta para t=0.95, v=1
  cv.onpointerdown(outro(0, 67.5));    // id 2 tenta pegar o primeiro ponto
  cv.onpointermove(outro(60, 10));     // id 2 tenta arrastar
  cv.onpointerup(outro(60, 10));       // id 2 tenta soltar
  assert.deepEqual(centrosCurva(cv, 2), [[0, 67.5], [228, 45]], "o ponto do id 1 segue na posição arrastada");
  assert.deepEqual(chamadas, [], "o up do id 2 não chama aoMudar");
  cv.onpointercancel(outro(60, 10));   // id 2 tenta cancelar
  assert.deepEqual(centrosCurva(cv, 2), [[0, 67.5], [228, 45]], "o cancel do id 2 não desfaz o arrasto do id 1");
  cv.onpointercancel(evento(60, 10));  // id 1 cancela: volta ao estado de antes do primeiro toque
  assert.deepEqual(centrosCurva(cv, 2), [[0, 67.5], [240, 67.5]], "o cancel do id 1 desfaz só o arrasto dele");
  assert.deepEqual(chamadas, []);
});

test("gradiente: segundo ponteiro não sobrescreve o arrasto: o pointerdown, o move e o up dele são ignorados", () => {
  const chamadas = [], ctx = editoresDeCanvas();
  const raiz = ctx.montarGradiente([[0, "#000000"], [1, "#ffffff"]], (p) => chamadas.push(p));
  const cv = raiz.filhos[0];
  const outro = (x, y) => ({ ...evento(x, y), pointerId: 2 });
  cv.onpointerdown(evento(240, 4)); // id 1 pega a última parada
  cv.onpointermove(evento(180, 4)); // id 1 arrasta para t=0.75
  cv.onpointerdown(outro(0, 4));    // id 2 tenta pegar a primeira parada
  cv.onpointermove(outro(60, 4));   // id 2 tenta arrastar
  cv.onpointerup(outro(60, 4));     // id 2 tenta soltar
  assert.deepEqual(marcadores(cv, 2), [0, 179.25], "a parada do id 1 segue na posição arrastada");
  assert.equal(raiz.filhos[1].value, "#ffffff", "a seleção segue a parada do id 1");
  assert.deepEqual(chamadas, [], "o up do id 2 não chama aoMudar");
  cv.onpointercancel(outro(60, 4)); // id 2 tenta cancelar
  assert.deepEqual(marcadores(cv, 2), [0, 179.25], "o cancel do id 2 não desfaz o arrasto do id 1");
  assert.equal(raiz.filhos[1].value, "#ffffff", "o cancel do id 2 não desfaz a seleção");
  cv.onpointercancel(evento(60, 4)); // id 1 cancela: volta ao estado de antes do primeiro toque
  assert.deepEqual(marcadores(cv, 2), [0, 239], "o cancel do id 1 desfaz só o arrasto dele");
  assert.equal(raiz.filhos[1].value, "#000000", "inclusive a seleção: volta à parada que estava selecionada");
  assert.deepEqual(chamadas, []);
});

test("curva: cancel após arrastar um ponto existente volta à posição original, sem aoMudar", () => {
  const chamadas = [], ctx = editoresDeCanvas();
  const cv = ctx.montarCurva([[0, 0.5], [1, 0.5]], (p) => chamadas.push(p));
  cv.onpointerdown(evento(240, 67.5)); // pega o último ponto, que já existia
  cv.onpointermove(evento(228, 45));   // arrasta para t=0.95, v=1
  cv.onpointercancel(evento(228, 45));
  assert.deepEqual(centrosCurva(cv, 2), [[0, 67.5], [240, 67.5]], "o ponto volta à posição de antes");
  assert.deepEqual(chamadas, [], "cancel não chama aoMudar");
});

test("gradiente: cancel após arrastar uma parada existente volta à posição original, sem aoMudar", () => {
  const chamadas = [], ctx = editoresDeCanvas();
  const raiz = ctx.montarGradiente([[0, "#000000"], [1, "#ffffff"]], (p) => chamadas.push(p));
  const cv = raiz.filhos[0];
  cv.onpointerdown(evento(240, 4)); // pega a última parada, que já existia
  cv.onpointermove(evento(180, 4)); // arrasta para t=0.75
  cv.onpointercancel(evento(180, 4));
  assert.deepEqual(marcadores(cv, 2), [0, 239], "a parada volta à posição de antes");
  assert.equal(raiz.filhos[1].value, "#000000", "a seleção volta à de antes");
  assert.deepEqual(chamadas, [], "cancel não chama aoMudar");
});

test("curva: contextmenu longe de qualquer ponto no meio do arrasto não muda nada e o arrasto continua", () => {
  const chamadas = [], ctx = editoresDeCanvas();
  const cv = ctx.montarCurva([[0, 0.5], [1, 0.5]], (p) => chamadas.push(p));
  cv.onpointerdown(evento(240, 67.5)); // pega o último ponto
  cv.onpointermove(evento(228, 45));   // arrasta para t=0.95, v=1
  cv.oncontextmenu(menu(120, 10));     // longe dos dois pontos: não apaga nada
  assert.deepEqual(chamadas, [], "contextmenu longe de ponto não chama aoMudar");
  assert.deepEqual(centrosCurva(cv, 2), [[0, 67.5], [228, 45]], "o desenho não muda");
  cv.onpointermove(evento(204, 22.5)); // o arrasto continua: t=0.85, v=1.5
  assert.deepEqual(centrosCurva(cv, 2), [[0, 67.5], [204, 22.5]], "o próximo pointermove segue arrastando");
  cv.onpointerup(evento(204, 22.5));
  assert.equal(JSON.stringify(chamadas), '[[[0,0.5],[0.85,1.5]]]', "pointerup chama aoMudar com a posição final");
});

test("gradiente: contextmenu longe de qualquer parada no meio do arrasto não muda nada e o arrasto continua", () => {
  const chamadas = [], ctx = editoresDeCanvas();
  const raiz = ctx.montarGradiente([[0, "#000000"], [1, "#ffffff"]], (p) => chamadas.push(p));
  const cv = raiz.filhos[0];
  cv.onpointerdown(evento(240, 4)); // pega a última parada
  cv.onpointermove(evento(180, 4)); // arrasta para t=0.75
  cv.oncontextmenu(menu(120, 4));   // longe das duas paradas: não apaga nada
  assert.deepEqual(chamadas, [], "contextmenu longe de parada não chama aoMudar");
  assert.deepEqual(marcadores(cv, 2), [0, 179.25], "o desenho não muda");
  cv.onpointermove(evento(210, 4)); // o arrasto continua: t=0.875
  assert.deepEqual(marcadores(cv, 2), [0, 209.125], "o próximo pointermove segue arrastando");
  cv.onpointerup(evento(210, 4));
  assert.equal(JSON.stringify(chamadas), '[[[0,"#000000"],[0.875,"#ffffff"]]]', "pointerup chama aoMudar com a posição final");
});
