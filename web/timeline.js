// Timeline: uma barra por camada (de start até o fim), régua com cabeça de reprodução e controles de tempo.
// shortcut: a cabeça de reprodução aparece só na régua (sem linha atravessando as camadas); melhorar com o uso.
var TIMELINE_FPS = 60;
var TIPOS_DE_CAMADA = ["flipbook", "particles", "flash", "shader"];

// `start` é opcional no parser; ausente vale 0.
function inicioDaCamada(camada) { return camada.start || 0; }

// Frame (60 fps) em que a camada deixa de mostrar algo. Partículas: última emissão + vida máxima, e a
// emissão contínua (rate) dura até o fim do efeito; shader: até o fim do efeito.
function fimDaCamada(camada, duracao) {
  var inicio = inicioDaCamada(camada);
  if (camada.type === "flipbook") return inicio + camada.frames * TIMELINE_FPS / camada.fps;
  if (camada.type === "flash") return inicio + camada.frames;
  if (camada.type === "particles") return (camada.rate > 0 ? duracao : inicio) + camada.life.max;
  return duracao;
}

// Frames que cabem na largura: a duração, ou mais se alguma camada passar dela.
function totalDaTimeline(efeito) {
  return Math.max.apply(null, efeito.layers.map(function (c) { return fimDaCamada(c, efeito.duration); })
    .concat(efeito.duration));
}

function elemento(tag, classe, texto) {
  var el = document.createElement(tag);
  el.className = classe || "";
  el.textContent = texto || "";
  return el;
}

function botao(texto, aoClicar) {
  var b = elemento("button", "", texto);
  b.onclick = aoClicar;
  return b;
}

function controles(acoes) {
  var raiz = elemento("div", "controles"), tipo = elemento("select"), quadro = elemento("span");
  var tocar = botao("", function () { acoes.alternar(); });
  tocar.id = "tocar";
  quadro.id = "quadro";
  TIPOS_DE_CAMADA.forEach(function (t) { tipo.append(new Option(t, t)); });
  raiz.append(botao("◀", function () { acoes.passo(-1); }), tocar, botao("▶", function () { acoes.passo(1); }),
              quadro, tipo, botao("Adicionar camada", function () { acoes.adicionar(tipo.value); }));
  return raiz;
}

function regua(total, acoes) {
  var linha = elemento("div", "linha"), trilha = elemento("div", "trilha regua"), cabeca = elemento("div", "cabeca");
  cabeca.id = "cabeca";
  trilha.dataset.total = total;
  trilha.append(cabeca);
  trilha.onpointerdown = function (e) {
    var r = trilha.getBoundingClientRect();
    acoes.buscar(Math.round((e.clientX - r.left) / r.width * total));
  };
  linha.append(elemento("span"), trilha, elemento("span"));
  return linha;
}

// Arrastar a barra muda o start (em frames inteiros); o efeito só é refeito ao soltar.
function ligarArrasto(barra, info, acoes) {
  var x0 = 0, atual = info.start;
  barra.onpointerdown = function (e) {
    x0 = e.clientX;
    atual = info.start;
    barra.setPointerCapture(e.pointerId);
  };
  barra.onpointermove = function (e) {
    if (!barra.hasPointerCapture(e.pointerId)) return;
    var largura = barra.parentNode.getBoundingClientRect().width;
    atual = Math.min(Math.max(Math.round(info.start + (e.clientX - x0) / largura * info.total), 0), info.total);
    barra.style.left = atual / info.total * 100 + "%";
  };
  barra.onpointerup = function () { if (atual !== info.start) acoes.mover(info.i, atual); };
}

function linhaDaCamada(i, efeito, total, acoes) {
  var c = efeito.layers[i], fim = fimDaCamada(c, efeito.duration), n = efeito.layers.length;
  var linha = elemento("div", "linha"), trilha = elemento("div", "trilha"), barra = elemento("div", "barra " + c.type, c.type);
  barra.style.left = inicioDaCamada(c) / total * 100 + "%";
  barra.style.width = Math.max(fim - inicioDaCamada(c), 0) / total * 100 + "%";
  barra.title = "start " + inicioDaCamada(c) + " · fim " + Math.round(fim);
  ligarArrasto(barra, { i: i, start: inicioDaCamada(c), total: total }, acoes);
  trilha.append(barra);
  var subir = botao("↑", function () { acoes.deslocar(i, -1); }), descer = botao("↓", function () { acoes.deslocar(i, 1); });
  subir.disabled = i === 0;
  descer.disabled = i === n - 1;
  linha.append(elemento("span", "", i + " · " + c.type), trilha, elemento("span", "botoes"));
  linha.lastChild.append(subir, descer, botao("✕", function () { acoes.remover(i); }));
  return linha;
}

// `acoes`: alternar(), passo(delta), buscar(frame), mover(i, start), deslocar(i, delta), remover(i),
// adicionar(tipo), tocando().
function montarTimeline(efeito, acoes) {
  var raiz = document.getElementById("timeline"), total = totalDaTimeline(efeito);
  raiz.innerHTML = "";
  raiz.append(controles(acoes), regua(total, acoes));
  efeito.layers.forEach(function (_, i) { raiz.append(linhaDaCamada(i, efeito, total, acoes)); });
}

// Chamada a cada quadro da página: cabeça, número do quadro e rótulo do botão.
function atualizarCabeca(frame, duracao, tocando) {
  var cabeca = document.getElementById("cabeca"), quadro = document.getElementById("quadro");
  var total = cabeca ? +cabeca.parentNode.dataset.total : 0;
  if (!total) return;
  cabeca.style.left = frame / total * 100 + "%";
  quadro.textContent = "quadro " + frame + " / " + duracao;
  document.getElementById("tocar").textContent = tocando ? "Pausar" : "Tocar";
}

if (typeof module !== "undefined") module.exports = { fimDaCamada: fimDaCamada, inicioDaCamada: inicioDaCamada, totalDaTimeline: totalDaTimeline };
