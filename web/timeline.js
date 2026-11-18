// Timeline: uma barra por camada (de start até o fim), régua numerada com o fim do efeito, cabeça de reprodução
// em todas as faixas e controles de tempo. Arrastar a barra muda o start; clicar nela seleciona a camada.
var TIMELINE_FPS = 60;
var TIPOS_DE_CAMADA = ["flipbook", "particles", "flash", "shader", "trail", "screen", "particles3d", "trail3d"];
var PASSOS_DA_REGUA = [6, 12, 24, 60, 120];
var DICA_DA_ORDEM = "ordem de desenho: a de baixo fica por cima";

// `start` é opcional no parser; ausente vale 0.
function inicioDaCamada(camada) { return camada.start || 0; }

// Frame (60 fps) em que a camada deixa de mostrar algo. Partículas: última emissão + vida máxima, e a
// emissão contínua (rate) dura até o fim do efeito; particles3d com one_shot: a última partícula nasce em
// life·(1 − explosiveness) e vive life, então acaba em start + life·(2 − explosiveness); sem one_shot, até o
// fim do efeito. Shader, rastro e tela: até o fim do efeito.
// end (Fase 6G): a camada para no quadro end, então a barra não passa dele.
function fimDaCamada(camada, duracao) {
  var fim = fimSemEnd(camada, duracao);
  return camada.end !== undefined ? Math.min(fim, camada.end) : fim;
}

function fimSemEnd(camada, duracao) {
  var inicio = inicioDaCamada(camada);
  if (camada.type === "flipbook") return inicio + camada.frames * TIMELINE_FPS / camada.fps;
  if (camada.type === "flash") return inicio + camada.frames;
  if (camada.type === "particles") return (camada.rate > 0 ? duracao : inicio) + camada.life.max;
  if (camada.type === "particles3d" && camada.one_shot) return inicio + camada.life * (2 - (camada.explosiveness || 0));
  return duracao;
}

// Frames que cabem na largura: a duração, ou mais se alguma camada passar dela.
function totalDaTimeline(efeito) {
  return Math.max.apply(null, efeito.layers.map(function (c) { return fimDaCamada(c, efeito.duration); })
    .concat(efeito.duration));
}

// Frame inteiro mais próximo de q, limitado a [0, total] (o último frame também é inteiro).
function limitarQuadro(q, total) { return Math.min(Math.max(Math.round(q), 0), Math.floor(total)); }

// Frame sob o x (px, a partir da borda esquerda) de uma trilha de `largura` px que mostra `total` frames.
function quadroEm(x, largura, total) { return limitarQuadro(x / largura * total, total); }

// Start de uma barra arrastada `dx` px a partir do start `inicio`.
function inicioArrastado(inicio, dx, largura, total) { return limitarQuadro(inicio + dx / largura * total, total); }

// Menor passo da régua (em frames) com no máximo 20 marcas.
function passoDaRegua(total) {
  var passo = PASSOS_DA_REGUA.find(function (p) { return total / p <= 20; });
  return passo || Math.ceil(total / 20);
}

// Seleção depois de remover a camada i: a mesma camada continua selecionada; a removida deixa nenhuma.
function selecaoAposRemover(sel, i) { return sel === i ? -1 : sel > i ? sel - 1 : sel; }

// Seleção depois de deslocar a camada i por `delta`: a selecionada acompanha a troca.
function selecaoAposDeslocar(sel, i, delta) { return sel === i ? i + delta : sel === i + delta ? i : sel; }

// Camada selecionada depois de um efeito de n camadas: a que existe, ou nenhuma (-1).
function selecaoValida(sel, n) { return sel >= 0 && sel < n ? sel : -1; }

function elemento(tag, classe, texto) {
  var el = document.createElement(tag);
  el.className = classe || "";
  el.textContent = texto || "";
  return el;
}

function botao(texto, aoClicar, dica) {
  var b = elemento("button", "", texto);
  b.onclick = aoClicar;
  if (dica) b.title = dica;
  return b;
}

// Posiciona um elemento no frame q de uma timeline de `total` frames (em %).
function posicionado(el, q, total) {
  el.style.left = q / total * 100 + "%";
  return el;
}

function controles(acoes) {
  var raiz = elemento("div", "controles"), tipo = elemento("select"), quadro = elemento("span");
  var tocar = botao("", function () { acoes.alternar(); }, "espaço");
  tocar.id = "tocar";
  quadro.id = "quadro";
  TIPOS_DE_CAMADA.forEach(function (t) { tipo.append(new Option(t, t)); });
  raiz.append(botao("◀", function () { acoes.passo(-1); }, "seta esquerda: um quadro"), tocar,
              botao("▶", function () { acoes.passo(1); }, "seta direita: um quadro"),
              quadro, tipo, botao("Adicionar camada", function () { acoes.adicionar(tipo.value); }));
  return raiz;
}

// Marca numerada em cada passo da régua (o frame 0 também).
function marcasDaRegua(total) {
  var passo = passoDaRegua(total), nos = [];
  for (var q = 0; q <= total; q += passo) nos.push(posicionado(elemento("span", "marca", String(q)), q, total));
  return nos;
}

// Linha vertical onde o efeito acaba, quando a régua passa da duração.
function fimDoEfeito(duracao, total) {
  if (total <= duracao) return [];
  var f = posicionado(elemento("div", "fim"), duracao, total);
  f.title = "fim do efeito: " + duracao + " frames";
  return [f];
}

function regua(efeito, total, acoes) {
  var linha = elemento("div", "linha"), trilha = elemento("div", "trilha regua");
  trilha.append(...marcasDaRegua(total), ...fimDoEfeito(efeito.duration, total), elemento("div", "cabeca"));
  trilha.onpointerdown = function (e) {
    var r = trilha.getBoundingClientRect();
    acoes.buscar(quadroEm(e.clientX - r.left, r.width, total));
  };
  linha.append(elemento("span"), trilha, elemento("span"));
  return linha;
}

// Arrastar a barra muda o start em frames inteiros (o efeito só é refeito ao soltar); soltar sem mover seleciona;
// cancelar (pointercancel) devolve a barra ao start.
function ligarArrasto(barra, info, acoes) {
  var x0 = 0, atual = info.start, ativo = false;
  barra.onpointerdown = function (e) {
    if (e.button !== 0) return;
    ativo = true; x0 = e.clientX; atual = info.start;
    barra.setPointerCapture(e.pointerId);
    barra.classList.add("arrastando");
  };
  barra.onpointermove = function (e) {
    if (!ativo) return;
    atual = inicioArrastado(info.start, e.clientX - x0, barra.parentNode.getBoundingClientRect().width, info.total);
    barra.style.left = atual / info.total * 100 + "%";
    barra.textContent = "start " + atual;
  };
  barra.onpointerup = function () {
    if (!ativo) return;
    ativo = false;
    soltarBarra(barra, info.rotulo);
    if (atual !== info.start) acoes.mover(info.i, atual);
    else acoes.selecionar(info.i);
  };
  barra.onpointercancel = function () {
    if (!ativo) return;
    ativo = false;
    soltarBarra(barra, info.rotulo);
    posicionado(barra, info.start, info.total);
  };
}

function soltarBarra(barra, rotulo) {
  barra.classList.remove("arrastando");
  barra.textContent = rotulo;
}

function linhaDaCamada(i, efeito, total, acoes) {
  var c = efeito.layers[i], inicio = inicioDaCamada(c), fim = fimDaCamada(c, efeito.duration), n = efeito.layers.length;
  var linha = elemento("div", "linha"), trilha = elemento("div", "trilha");
  var rotulo = rotuloDaCamada(c, i), barra = elemento("div", "barra " + c.type, rotulo);
  barra.dataset.i = i;
  posicionado(barra, inicio, total);
  barra.style.width = Math.max(fim - inicio, 0) / total * 100 + "%";
  barra.title = "start " + inicio + " · fim " + Math.round(fim) + " (arraste para mudar o start)";
  ligarArrasto(barra, { i: i, start: inicio, total: total, rotulo: rotulo }, acoes);
  trilha.append(barra, elemento("div", "cabeca"));
  var subir = botao("↑", function () { acoes.deslocar(i, -1); }, DICA_DA_ORDEM);
  var descer = botao("↓", function () { acoes.deslocar(i, 1); }, DICA_DA_ORDEM);
  subir.disabled = i === 0;
  descer.disabled = i === n - 1;
  linha.append(elemento("span", "", rotulo), trilha, elemento("span", "botoes"));
  linha.lastChild.append(elemento("span", "rotulo", "ordem"), subir, descer,
                         botao("⎘", function () { acoes.duplicar(i); }, "duplicar camada"),
                         botao("✕", function () { acoes.remover(i); }, "remover camada"));
  return linha;
}

// `acoes`: alternar(), passo(delta), buscar(frame), mover(i, start), deslocar(i, delta), duplicar(i), remover(i),
// adicionar(tipo), selecionar(i). Usa `selecionada` (app.js) para destacar a barra.
function montarTimeline(efeito, acoes) {
  var raiz = document.getElementById("timeline"), total = totalDaTimeline(efeito);
  raiz.innerHTML = "";
  raiz.dataset.total = total;
  raiz.append(controles(acoes), regua(efeito, total, acoes));
  efeito.layers.forEach(function (_, i) { raiz.append(linhaDaCamada(i, efeito, total, acoes)); });
  atualizarSelecao();
}

// Destaca a barra da camada selecionada.
function atualizarSelecao() {
  document.querySelectorAll("#timeline .barra").forEach(function (b) {
    b.classList.toggle("selecionada", +b.dataset.i === selecionada);
  });
}

// Chamada a cada quadro da página: cabeça em todas as faixas, número do quadro e rótulo do botão.
function atualizarCabeca(frame, duracao, tocando) {
  var raiz = document.getElementById("timeline"), total = +raiz.dataset.total;
  if (!total) return;
  raiz.querySelectorAll(".cabeca").forEach(function (c) { c.style.left = frame / total * 100 + "%"; });
  document.getElementById("quadro").textContent = "quadro " + frame + " / " + duracao;
  document.getElementById("tocar").textContent = tocando ? "Pausar" : "Tocar";
}

if (typeof module !== "undefined") {
  module.exports = {
    fimDaCamada: fimDaCamada, inicioDaCamada: inicioDaCamada, totalDaTimeline: totalDaTimeline,
    quadroEm: quadroEm, inicioArrastado: inicioArrastado, passoDaRegua: passoDaRegua,
    selecaoAposRemover: selecaoAposRemover, selecaoAposDeslocar: selecaoAposDeslocar, selecaoValida: selecaoValida,
    TIPOS_DE_CAMADA: TIPOS_DE_CAMADA,
  };
}
