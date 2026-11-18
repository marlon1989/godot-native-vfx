// Entrada da página (teclado, foco, isolamento do canvas GLFW), ligação de controles e boot.

function monitorarCliques(no) {
  if (!no || typeof no.addEventListener !== "function") return;
  no.addEventListener("mousedown", function (e) {
    if (e && e.target !== document.activeElement) cliqueAtivo = true;
  }, true);
}

function despacharRemontagem(agendar) {
  if (!remontagemPendente) return;
  var pend = remontagemPendente;
  remontagemPendente = null;
  agendar(function () { if (efeito && !cliqueAtivo && !tabAtivo) remontarPainel(pend.opcoes); });
}

function aoSoltarMouse() {
  if (!cliqueAtivo) return;
  cliqueAtivo = false;
  var porQuadro = typeof requestAnimationFrame === "function" ? requestAnimationFrame :
    (typeof setTimeout === "function" ? function (f) { setTimeout(f, 0); } : function (f) { Promise.resolve().then(f); });
  despacharRemontagem(porQuadro);
}

// Teclas: o que cada ação faz (acaoDoTeclado, em efeito.js, decide qual é).
var ACOES_DE_TECLA = {
  salvar: function () {
    document.activeElement.blur(); // um campo com edição pendente fecha antes de gravar
    return salvar();
  },
  desfazer: function () { return andarHistorico("desfazer"); },
  refazer: function () { return andarHistorico("refazer"); },
  alternar: function () { acoesDaTimeline.alternar(); },
  "passo-1": function () { acoesDaTimeline.passo(-1); },
  "passo+1": function () { acoesDaTimeline.passo(1); },
};

function teclaEmPainel(alvo) {
  return !!(alvo && typeof alvo.closest === "function" && alvo.closest("#painel, #timeline, #erro"));
}

// O runtime GLFW do Emscripten registra keydown/keypress/keyup em `window` com captura e cancela Tab/Backspace
// (além de repassar `t` para a cena); filtramos quando o foco está nos painéis da UI para preservar a digitação/Tab.
function isolarTeclasDoCanvas(win) {
  if (!win || typeof win.addEventListener !== "function") return;
  var orig = win.addEventListener;
  win.addEventListener = function (tipo, fn, opc) {
    if ((tipo !== "keydown" && tipo !== "keypress" && tipo !== "keyup") || opc !== true || typeof fn !== "function") {
      return orig.apply(win, arguments);
    }
    return orig.call(win, tipo, function (e) { if (!teclaEmPainel(e && e.target)) return fn.call(this, e); }, opc);
  };
}

function aoTeclar(e) {
  var acao = acaoDoTeclado(e, { tag: e.target.tagName, tipo: e.target.type });
  if (!acao) return;
  e.preventDefault();
  ACOES_DE_TECLA[acao]();
}

function acompanharQuadro() {
  atualizarCabeca(Module.ccall("vfx_frame", "number", [], []), efeito ? efeito.duration : 0, tocando);
  requestAnimationFrame(acompanharQuadro);
}

function terminaCom(sufixo) {
  return function (arquivo) { return arquivo.slice(-sufixo.length) === sufixo; };
}

function aoPressionarTab(e) {
  if (!e || e.key !== "Tab" || typeof setTimeout !== "function") return;
  tabAtivo = true;
  setTimeout(function () {
    tabAtivo = false;
    despacharRemontagem(function (f) { f(); });
  }, 0);
}

function ligarMonitorCliques() {
  var campos = document.getElementById("campos");
  monitorarCliques(campos);
  monitorarCliques(document.getElementById("timeline"));
  if (campos && typeof campos.addEventListener === "function") campos.addEventListener("keydown", aoPressionarTab, true);
  if (typeof window === "undefined" || typeof window.addEventListener !== "function") return;
  window.addEventListener("mouseup", aoSoltarMouse, true);
  window.addEventListener("pointercancel", aoSoltarMouse, true);
  window.addEventListener("blur", aoSoltarMouse);
}

function ligarControles() {
  document.getElementById("efeitos").onchange = function (e) {
    if (!naoSalvo() || confirm("Descartar as alterações não salvas?")) abrir(e.target.value);
    else e.target.value = ARQUIVO;
  };
  document.getElementById("novo").onclick = novo;
  document.getElementById("fecharErro").onclick = function () { mostrar(""); };
  document.getElementById("fundo").onchange = function (e) {
    Module.ccall("stage_set_background", null, ["number"], [e.target.selectedIndex]);
  };
  document.getElementById("alvo").onchange = function (e) {
    Module.ccall("stage_set_target", null, ["number"], [e.target.selectedIndex]);
  };
  document.getElementById("salvar").onclick = salvar;
  document.getElementById("desfazer").onclick = ACOES_DE_TECLA.desfazer;
  document.getElementById("refazer").onclick = ACOES_DE_TECLA.refazer;
  ligarMonitorCliques();
  document.addEventListener("keydown", aoTeclar);
  window.onbeforeunload = function (e) {
    if (!naoSalvo()) return;
    e.preventDefault();
    e.returnValue = "";
  };
  new EventSource("/events").onmessage = function (e) { return aoMudarEmDisco(e.data); };
}

function descobrirTexturas3d(fs) {
  var caminhos = [], codificador = new TextEncoder();
  function visitar(pasta) {
    fs.readdir(pasta).forEach(function (nome) {
      if (nome === "." || nome.includes("..") || nome.includes("\\")) return;
      var caminho = pasta + "/" + nome, relativo = caminho.slice("/sprites/".length);
      if (fs.isDir(fs.stat(caminho).mode)) visitar(caminho);
      else if (relativo.length > 4 && relativo.endsWith(".png") && codificador.encode(relativo).length < 64) {
        caminhos.push(relativo);
      }
    });
  }
  visitar("/sprites");
  return caminhos.sort();
}

async function iniciar() {
  folhas = Module.FS.readdir("/sprites").filter(terminaCom(".png")).map(function (a) { return a.slice(0, -4); }).sort();
  texturas3d = descobrirTexturas3d(Module.FS);
  shaders = (await buscarJson("/shaders/")).map(function (a) { return a.slice(0, -3); });
  ligarControles();
  montarImportar();
  acompanharQuadro();
  var nomes = await listarEfeitos();
  if (nomes.length) await abrir(nomes.indexOf("teste.json") < 0 ? nomes[0] : "teste.json");
  await listarEfeitos();
}
