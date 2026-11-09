// Editor de curva: canvas com pontos [t, v]. Clique adiciona, arrastar move, botão direito remove.
// shortcut: o eixo vertical é fixo na criação do editor (de min(0, pontos) a max(2, pontos)); para valores
// fora dele, edite o JSON; melhorar com zoom vertical.
var Paradas = typeof require === "function" ? require("./paradas.js") : Paradas;

var CURVA_W = 240, CURVA_H = 90, CURVA_RAIO = 8;

// Interpolação linear entre os pontos, igual à do runtime (stops_at em src/vfx_json.c).
function curvaEm(pontos, t) {
  var s = Paradas.segmento(pontos, t);
  return s[0] + (s[1] - s[0]) * s[2];
}

function faixaDaCurva(pontos) {
  var v = pontos.map(function (p) { return p[1]; });
  return [Math.min.apply(null, v.concat(0)), Math.max.apply(null, v.concat(2))];
}

function desenharCurva(ed) {
  var g = ed.cv.getContext("2d"), f = ed.f;
  var y = function (v) { return CURVA_H - (v - f[0]) / (f[1] - f[0]) * CURVA_H; };
  g.fillStyle = "#111";
  g.fillRect(0, 0, CURVA_W, CURVA_H);
  g.strokeStyle = "#6cf";
  g.beginPath();
  for (var k = 0; k <= CURVA_W; k++) g.lineTo(k, y(curvaEm(ed.p, k / CURVA_W)));
  g.stroke();
  g.fillStyle = "#fff";
  ed.p.forEach(function (p) {
    g.beginPath();
    g.arc(p[0] * CURVA_W, y(p[1]), 4, 0, 2 * Math.PI);
    g.fill();
  });
}

// [t, v] do ponteiro e o índice do ponto a menos de CURVA_RAIO pixels (-1 se nenhum).
function lerPonteiro(ed, e) {
  var r = ed.cv.getBoundingClientRect(), f = ed.f;
  var t = (e.clientX - r.left) / r.width, y = (e.clientY - r.top) / r.height;
  var v = Math.round((f[1] - y * (f[1] - f[0])) * 1000) / 1000;
  var perto = -1;
  ed.p.forEach(function (p, i) {
    var dx = (p[0] - t) * r.width, dy = ((f[1] - p[1]) / (f[1] - f[0]) - y) * r.height;
    if (Math.hypot(dx, dy) < CURVA_RAIO) perto = i;
  });
  return { t: t, v: Math.min(Math.max(v, f[0]), f[1]), perto: perto };
}

function comecarArrastoCurva(ed, e) {
  if (e.button !== 0 || ed.i >= 0) return; // com um arrasto em curso, outro ponteiro é ignorado
  var m = lerPonteiro(ed, e), antes = ed.p;
  if (m.perto < 0) {
    ed.p = Paradas.adicionar(antes, m.t, m.v);
    if (ed.p === antes) return; // 16 pontos (ou t repetido): nada foi adicionado, nada a arrastar
    m.perto = ed.p.findIndex(function (p) { return antes.indexOf(p) < 0; });
  }
  ed.antes = antes;
  ed.i = m.perto;
  ed.id = e.pointerId;
  ed.cv.setPointerCapture(e.pointerId);
  desenharCurva(ed);
}

function arrastarCurva(ed, e) {
  var m = lerPonteiro(ed, e);
  ed.p = Paradas.mover(ed.p, ed.i, m.t, m.v);
  desenharCurva(ed);
}

function apagarPontoCurva(ed, e) {
  var m = lerPonteiro(ed, e);
  if (m.perto < 0) return;
  ed.i = -1; // apagar confirma o arrasto em curso: o estado já inclui o arrasto
  ed.p = Paradas.remover(ed.p, m.perto);
  desenharCurva(ed);
  ed.aoMudar(ed.p);
}

// `aoMudar(pontos)` é chamado ao soltar o ponto ou apagar um; `pontos` não é alterado.
function montarCurva(pontos, aoMudar) {
  var cv = document.createElement("canvas");
  var ed = { cv: cv, p: pontos, f: faixaDaCurva(pontos), i: -1, aoMudar: aoMudar };
  cv.width = CURVA_W;
  cv.height = CURVA_H;
  cv.style.width = "100%";
  cv.onpointerdown = function (e) { comecarArrastoCurva(ed, e); };
  cv.onpointermove = function (e) { if (ed.i >= 0 && e.pointerId === ed.id) arrastarCurva(ed, e); };
  cv.onpointerup = function (e) { if (ed.i >= 0 && e.pointerId === ed.id) { ed.i = -1; aoMudar(ed.p); } };
  cv.onpointercancel = function (e) { if (ed.i >= 0 && e.pointerId === ed.id) { ed.i = -1; ed.p = ed.antes; desenharCurva(ed); } };
  cv.oncontextmenu = function (e) { e.preventDefault(); apagarPontoCurva(ed, e); };
  desenharCurva(ed);
  return cv;
}

if (typeof module !== "undefined") module.exports = { curvaEm: curvaEm };
