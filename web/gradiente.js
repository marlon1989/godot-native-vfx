// Editor de gradiente: paradas [t, "#rrggbb[aa]"] ou [t, [r, g, b, a]]. Clique adiciona, arrastar o marcador
// move, botão direito remove; a parada escolhida tem seletor de cor e de alfa.
var Paradas = typeof require === "function" ? require("./paradas.js") : Paradas;

var GRAD_W = 240, GRAD_BARRA = 16, GRAD_H = 24, GRAD_RAIO = 7;
var GRAD_MAX_RGB = 1e6;

// "#rrggbb" ou "#rrggbbaa" -> [r, g, b, a] (a = 255 se omitido).
function paraRgba(hex) {
  return [1, 3, 5, 7].map(function (k) { return k < hex.length ? parseInt(hex.substr(k, 2), 16) : 255; });
}

// [r, g, b, a] -> "#rrggbb", com "aa" só se o alfa não for 255.
function deRgba(c) {
  var canais = c[3] === undefined || c[3] === 255 ? c.slice(0, 3) : c.slice(0, 4);
  return "#" + canais.map(function (x) { return ("0" + x.toString(16)).slice(-2); }).join("");
}

function rampaHdr(paradas) { return Array.isArray(paradas[0][1]); }

// Interpolação por canal, com arredondamento apenas no formato de 8 bits.
function gradienteEm(paradas, t) {
  var s = Paradas.segmento(paradas, t), hdr = rampaHdr(paradas);
  var a = hdr ? s[0] : paraRgba(s[0]), b = hdr ? s[1] : paraRgba(s[1]);
  return a.map(function (x, k) {
    var v = x + (b[k] - x) * s[2];
    return hdr ? v : Math.floor(v + 0.5);
  });
}

function intensidadeHdr(c) { return Math.max(1, c[0], c[1], c[2]); }

function rgbParaTela(rgb, escala) {
  return rgb.slice(0, 3).map(function (x) { return Math.round(Math.min(x / escala, 1) * 255); });
}

function desenharGradiente(ed) {
  var g = ed.cv.getContext("2d");
  g.fillStyle = "#888";
  g.fillRect(0, 0, GRAD_W, GRAD_H);
  for (var x = 0; x < GRAD_W; x++) {
    var c = gradienteEm(ed.p, x / (GRAD_W - 1));
    var rgb = ed.hdr ? rgbParaTela(c, 1) : c.slice(0, 3);
    g.fillStyle = "rgba(" + rgb.join(",") + "," + c[3] / (ed.hdr ? 1 : 255) + ")";
    g.fillRect(x, 0, 1, GRAD_BARRA);
  }
  ed.p.forEach(function (p, i) {
    g.fillStyle = i === ed.sel ? "#fff" : "#222";
    g.fillRect(p[0] * (GRAD_W - 1) - 3, GRAD_BARRA, 6, GRAD_H - GRAD_BARRA);
  });
}

// Mostra a cor e o alfa da parada escolhida nos controles.
function sincronizarGradiente(ed) {
  var cor = ed.p[ed.sel][1], c = ed.hdr ? cor : paraRgba(cor);
  ed.cor.value = deRgba(ed.hdr ? rgbParaTela(c, intensidadeHdr(c)) : c.slice(0, 3));
  ed.alfa.value = ed.alfaNumero.value = c[3];
  ed.alfaNumero.defaultValue = ed.alfaNumero.value;
  if (ed.intensidade) {
    ed.intensidade.value = intensidadeHdr(c);
    ed.intensidade.defaultValue = ed.intensidade.value;
  }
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
    var cor = gradienteEm(antes, m.t);
    ed.p = Paradas.adicionar(antes, m.t, ed.hdr ? cor : deRgba(cor));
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

function gravarCorGradiente(ed, cor) {
  ed.i = -1; // a troca confirma o arrasto em curso: o estado já inclui o arrasto
  ed.p = ed.p.map(function (p, i) { return i === ed.sel ? [p[0], cor] : p; });
  sincronizarGradiente(ed);
  desenharGradiente(ed);
  ed.aoMudar(ed.p);
}

function trocarAlfaGradiente(ed, texto) {
  var alfa = Number(texto);
  if (texto === "" || !Number.isFinite(alfa)) return sincronizarGradiente(ed);
  var cor = ed.p[ed.sel][1], c = ed.hdr ? cor.slice() : paraRgba(cor);
  c[3] = Math.min(Math.max(ed.hdr ? alfa : Math.round(alfa), 0), ed.hdr ? 1 : 255);
  gravarCorGradiente(ed, ed.hdr ? c : deRgba(c));
}

function aplicarIntensidadeHdr(rgb, intensidade) {
  var pico = Math.max(rgb[0], rgb[1], rgb[2]) || 1;
  return rgb.map(function (x) { return x / pico * intensidade; });
}

function trocarRgbGradiente(ed) {
  var cor = ed.p[ed.sel][1], rgb = paraRgba(ed.cor.value).slice(0, 3);
  if (!ed.hdr) return gravarCorGradiente(ed, deRgba(rgb.concat(paraRgba(cor)[3])));
  var intensidade = intensidadeHdr(cor);
  rgb = intensidade > 1 ? aplicarIntensidadeHdr(rgb, intensidade) : rgb.map(function (x) { return x / 255; });
  gravarCorGradiente(ed, rgb.concat(cor[3]));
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

function entradaAlfaGradiente(tipo, hdr) {
  var entrada = document.createElement("input");
  entrada.type = tipo;
  entrada.min = 0;
  entrada.max = hdr ? 1 : 255;
  entrada.step = hdr ? "any" : 1;
  entrada.setAttribute("aria-label", "Alfa da parada");
  entrada.setAttribute("data-foco-campo", "gradient.alpha");
  return entrada;
}

function montarIntensidadeGradiente(ed) {
  var n = document.createElement("input");
  n.type = "number";
  n.min = 1;
  n.max = GRAD_MAX_RGB;
  n.step = "any";
  n.setAttribute("data-foco-campo", "gradient.intensity");
  n.setAttribute("aria-label", "Multiplicador HDR");
  n.title = "Multiplicador HDR";
  n.onchange = function () {
    var v = Number(n.value), c = ed.p[ed.sel][1];
    if (!(v >= 1 && v <= GRAD_MAX_RGB)) return sincronizarGradiente(ed);
    gravarCorGradiente(ed, aplicarIntensidadeHdr(c.slice(0, 3), v).concat(c[3]));
  };
  return n;
}

// `aoMudar(paradas)` é chamado ao soltar um marcador, apagar um ou mudar cor/alfa; `paradas` não é alterado.
function montarGradiente(paradas, aoMudar) {
  var raiz = document.createElement("div"), hdr = rampaHdr(paradas);
  var ed = { cv: document.createElement("canvas"), cor: document.createElement("input"),
    hdr: hdr, alfa: entradaAlfaGradiente("range", hdr), alfaNumero: entradaAlfaGradiente("number", hdr),
    apagar: document.createElement("button"), p: paradas, sel: 0, i: -1, aoMudar: aoMudar };
  ed.cv.width = GRAD_W;
  ed.cv.height = GRAD_H;
  ed.cv.style.width = "100%";
  ed.cor.type = "color";
  ed.cor.setAttribute("data-foco-campo", "gradient.color");
  ed.cor.setAttribute("aria-label", "Cor da parada");
  ed.cor.oninput = function () { trocarRgbGradiente(ed); };
  ed.alfa.oninput = function () { trocarAlfaGradiente(ed, ed.alfa.value); };
  ed.alfaNumero.onchange = function () { trocarAlfaGradiente(ed, ed.alfaNumero.value); };
  ed.apagar.textContent = "remover parada";
  ed.apagar.onclick = function () { apagarParadaGradiente(ed, ed.sel); };
  ligarPonteiroGradiente(ed);
  var controles = [ed.cv, ed.cor, ed.alfa, ed.alfaNumero];
  if (hdr) controles.push(ed.intensidade = montarIntensidadeGradiente(ed));
  controles.push(ed.apagar);
  raiz.append(...controles);
  sincronizarGradiente(ed);
  desenharGradiente(ed);
  return raiz;
}

if (typeof module !== "undefined") module.exports = { gradienteEm: gradienteEm, paraRgba: paraRgba, deRgba: deRgba };
