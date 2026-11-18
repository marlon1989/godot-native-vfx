// Editor de gradiente: paradas [t, "#rrggbb[aa]"]. Clique na barra adiciona uma parada, arrastar o marcador
// move, botão direito remove; a parada escolhida tem seletor de cor e de alfa.
var Paradas = typeof require === "function" ? require("./paradas.js") : Paradas;

var GRAD_W = 240, GRAD_BARRA = 16, GRAD_H = 24, GRAD_RAIO = 7;

// "#rrggbb" ou "#rrggbbaa" -> [r, g, b, a] (a = 255 se omitido).
function paraRgba(hex) {
  return [1, 3, 5, 7].map(function (k) { return k < hex.length ? parseInt(hex.substr(k, 2), 16) : 255; });
}

// [r, g, b, a] -> "#rrggbb", com "aa" só se o alfa não for 255.
function deRgba(c) {
  var canais = c[3] === undefined || c[3] === 255 ? c.slice(0, 3) : c.slice(0, 4);
  return "#" + canais.map(function (x) { return ("0" + x.toString(16)).slice(-2); }).join("");
}

// Interpolação por canal, arredondada como o parser C ao amostrar.
function gradienteEm(paradas, t) {
  var s = Paradas.segmento(paradas, t), a = paraRgba(s[0]), b = paraRgba(s[1]);
  return a.map(function (x, k) { return Math.floor(x + (b[k] - x) * s[2] + 0.5); });
}

function desenharGradiente(ed) {
  var g = ed.cv.getContext("2d");
  g.fillStyle = "#888";
  g.fillRect(0, 0, GRAD_W, GRAD_H);
  for (var x = 0; x < GRAD_W; x++) {
    var c = gradienteEm(ed.p, x / (GRAD_W - 1));
    g.fillStyle = "rgba(" + c[0] + "," + c[1] + "," + c[2] + "," + c[3] / 255 + ")";
    g.fillRect(x, 0, 1, GRAD_BARRA);
  }
  ed.p.forEach(function (p, i) {
    g.fillStyle = i === ed.sel ? "#fff" : "#222";
    g.fillRect(p[0] * (GRAD_W - 1) - 3, GRAD_BARRA, 6, GRAD_H - GRAD_BARRA);
  });
}

// Mostra a cor e o alfa da parada escolhida nos controles.
function sincronizarGradiente(ed) {
  var c = paraRgba(ed.p[ed.sel][1]);
  ed.cor.value = deRgba(c.slice(0, 3));
  ed.alfa.value = ed.alfaNumero.value = c[3];
  ed.apagar.disabled = ed.p.length <= 1;
}

function lerPonteiroGradiente(ed, e) {
  var r = ed.cv.getBoundingClientRect(), t = (e.clientX - r.left) / r.width;
  var perto = -1;
  ed.p.forEach(function (p, i) {
    if (Math.abs(p[0] - t) * r.width < GRAD_RAIO) perto = i;
  });
  return { t: t, perto: perto, naBarra: (e.clientY - r.top) / r.height * GRAD_H < GRAD_BARRA };
}

function comecarArrastoGradiente(ed, e) {
  if (e.button !== 0 || ed.i >= 0) return; // com um arrasto em curso, outro ponteiro é ignorado
  var m = lerPonteiroGradiente(ed, e), antes = ed.p;
  if (m.perto < 0 && !m.naBarra) return;
  if (m.perto < 0) {
    ed.p = Paradas.adicionar(antes, m.t, deRgba(gradienteEm(antes, m.t)));
    if (ed.p === antes) return; // 16 paradas (ou t repetido): nada foi adicionado, nada a selecionar
    m.perto = ed.p.findIndex(function (p) { return antes.indexOf(p) < 0; });
  }
  ed.antes = antes;
  ed.selAntes = ed.sel;
  ed.sel = ed.i = m.perto;
  ed.id = e.pointerId;
  ed.cv.setPointerCapture(e.pointerId);
  sincronizarGradiente(ed);
  desenharGradiente(ed);
}

function arrastarGradiente(ed, e) {
  var m = lerPonteiroGradiente(ed, e);
  ed.p = Paradas.mover(ed.p, ed.i, m.t, ed.p[ed.i][1]);
  desenharGradiente(ed);
}

function apagarParadaGradiente(ed, i) {
  if (i < 0) return;
  var p = Paradas.remover(ed.p, i);
  if (p === ed.p) return;
  ed.i = -1; // apagar confirma o arrasto em curso: o estado já inclui o arrasto
  ed.p = p;
  if (i < ed.sel) ed.sel--; else ed.sel = Math.min(ed.sel, ed.p.length - 1);
  sincronizarGradiente(ed);
  desenharGradiente(ed);
  ed.aoMudar(ed.p);
}

function trocarCorGradiente(ed, alfa) {
  ed.i = -1; // a troca confirma o arrasto em curso: o estado já inclui o arrasto
  var a = Math.min(Math.max(Math.round(alfa), 0), 255);
  var c = paraRgba(ed.cor.value).slice(0, 3).concat([a]);
  ed.p = ed.p.map(function (p, i) { return i === ed.sel ? [p[0], deRgba(c)] : p; });
  sincronizarGradiente(ed);
  desenharGradiente(ed);
  ed.aoMudar(ed.p);
}

function ligarPonteiroGradiente(ed) {
  ed.cv.onpointerdown = function (e) { comecarArrastoGradiente(ed, e); };
  ed.cv.onpointermove = function (e) { if (ed.i >= 0 && e.pointerId === ed.id) arrastarGradiente(ed, e); };
  ed.cv.onpointerup = function (e) { if (ed.i >= 0 && e.pointerId === ed.id) { ed.i = -1; ed.aoMudar(ed.p); } };
  ed.cv.onpointercancel = function (e) {
    if (ed.i < 0 || e.pointerId !== ed.id) return;
    ed.i = -1; ed.p = ed.antes; ed.sel = ed.selAntes;
    sincronizarGradiente(ed);
    desenharGradiente(ed);
  };
  ed.cv.oncontextmenu = function (e) { e.preventDefault(); apagarParadaGradiente(ed, lerPonteiroGradiente(ed, e).perto); };
}

function entradaAlfaGradiente(tipo) {
  var entrada = document.createElement("input");
  entrada.type = tipo;
  entrada.min = 0;
  entrada.max = 255;
  entrada.step = 1;
  entrada.setAttribute("aria-label", "Alfa da parada");
  return entrada;
}

// `aoMudar(paradas)` é chamado ao soltar um marcador, apagar um ou mudar cor/alfa; `paradas` não é alterado.
function montarGradiente(paradas, aoMudar) {
  var raiz = document.createElement("div");
  var ed = { cv: document.createElement("canvas"), cor: document.createElement("input"),
    alfa: entradaAlfaGradiente("range"), alfaNumero: entradaAlfaGradiente("number"),
    apagar: document.createElement("button"), p: paradas, sel: 0, i: -1, aoMudar: aoMudar };
  ed.cv.width = GRAD_W;
  ed.cv.height = GRAD_H;
  ed.cv.style.width = "100%";
  ed.cor.type = "color";
  ed.cor.oninput = ed.alfa.oninput = function () { trocarCorGradiente(ed, +ed.alfa.value); };
  ed.alfaNumero.onchange = function () { trocarCorGradiente(ed, +ed.alfaNumero.value); };
  ed.apagar.textContent = "remover parada";
  ed.apagar.onclick = function () { apagarParadaGradiente(ed, ed.sel); };
  ligarPonteiroGradiente(ed);
  raiz.append(ed.cv, ed.cor, ed.alfa, ed.alfaNumero, ed.apagar);
  sincronizarGradiente(ed);
  desenharGradiente(ed);
  return raiz;
}

if (typeof module !== "undefined") module.exports = { gradienteEm: gradienteEm, paraRgba: paraRgba, deRgba: deRgba };
