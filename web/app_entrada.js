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
  agendar(function () {
    if (!efeito) return;
    if (cliqueAtivo || tabAtivo) { remontagemPendente = remontagemPendente || pend; return; }
    remontarPainel(pend.opcoes);
  });
}

function aoSoltarMouse() {
  if (!cliqueAtivo) return;
  cliqueAtivo = false;
  var porQuadro = typeof requestAnimationFrame === "function" ? requestAnimationFrame :
    (typeof setTimeout === "function" ? function (f) { setTimeout(f, 0); } : function (f) { Promise.resolve().then(f); });
  despacharRemontagem(porQuadro);
}

var ACOES_DE_TECLA = {
  salvar: function () {
    document.activeElement.blur();
    return salvar();
  },
  desfazer: function () { return andarHistorico("desfazer"); },
  refazer: function () { return andarHistorico("refazer"); },
  alternar: function () { acoesDaTimeline.alternar(); },
  "passo-1": function () { acoesDaTimeline.passo(-1); },
  "passo+1": function () { acoesDaTimeline.passo(1); },
  alternarCamera: function () { definirModoCamera(orbitaCamera ? "fixa" : "orbita"); },
  resetarCamera: resetarCamera,
  focarOrigem: focarOrigem,
};

function teclaEmPainel(alvo) {
  return !!(alvo && typeof alvo.closest === "function" && alvo.closest("#painel, #timeline, #erro"));
}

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
  if (typeof sincronizarAvisoRuntime === "function") sincronizarAvisoRuntime();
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
  if (typeof window === "undefined" || !window || typeof window.addEventListener !== "function") return;
  window.addEventListener("mouseup", aoSoltarMouse, true);
  window.addEventListener("pointercancel", aoSoltarMouse, true);
  window.addEventListener("blur", aoSoltarMouse);
}

var arrasteCamera = null;

function iniciarArrasteCamera(canvas, e) {
  if (!orbitaCamera || arrasteCamera || ![0, 1, 2].includes(e.button)) return;
  if (![e.clientX, e.clientY].every(Number.isFinite)) return;
  e.preventDefault();
  if (typeof canvas.focus === "function") canvas.focus();
  if (typeof canvas.setPointerCapture === "function") canvas.setPointerCapture(e.pointerId);
  arrasteCamera = { canvas: canvas, id: e.pointerId, x: e.clientX, y: e.clientY, pan: e.button !== 0 || e.shiftKey };
  if (canvas.classList) canvas.classList.add("arrastando");
}

function moverCamera(e) {
  if (!orbitaCamera || !arrasteCamera || e.pointerId !== arrasteCamera.id || typeof CameraOrbita === "undefined") return;
  var dx = e.clientX - arrasteCamera.x, dy = e.clientY - arrasteCamera.y;
  if (![dx, dy].every(Number.isFinite)) return;
  orbitaCamera = arrasteCamera.pan ? CameraOrbita.panOrbita(orbitaCamera, dx, dy, arrasteCamera.canvas.clientHeight) :
    CameraOrbita.orbitar(orbitaCamera, dx, dy);
  arrasteCamera.x = e.clientX;
  arrasteCamera.y = e.clientY;
  enviarCameraOrbita();
}

function cancelarArrasteCamera() {
  if (!arrasteCamera) return;
  var canvas = arrasteCamera.canvas, id = arrasteCamera.id;
  arrasteCamera = null;
  if (canvas.classList) canvas.classList.remove("arrastando");
  if (typeof canvas.hasPointerCapture === "function" && canvas.hasPointerCapture(id) &&
      typeof canvas.releasePointerCapture === "function") canvas.releasePointerCapture(id);
}

function soltarPonteiroDaCamera(e) {
  if (arrasteCamera && e.pointerId === arrasteCamera.id) cancelarArrasteCamera();
}

function zoomDaCamera(e) {
  if (!orbitaCamera || typeof CameraOrbita === "undefined") return;
  e.preventDefault();
  orbitaCamera = CameraOrbita.zoomOrbita(orbitaCamera, e.deltaY, e.deltaMode);
  enviarCameraOrbita();
}

function focarOrigem() {
  if (!orbitaCamera || typeof CameraOrbita === "undefined") return;
  var atual = typeof emAbertura !== "undefined" && emAbertura ? emAbertura.efeito : efeito;
  var frame = typeof Module !== "undefined" && Module && typeof Module.ccall === "function" ?
    Module.ccall("vfx_frame", "number", [], []) : 0;
  if (!Number.isFinite(frame)) frame = 0;
  var centro = CameraOrbita.centroDoEfeito3d(atual, frame);
  orbitaCamera = CameraOrbita.focarOrigem(orbitaCamera, centro);
  enviarCameraOrbita();
}

function ligarCameraOrbita() {
  if (typeof CameraOrbita === "undefined") return;
  var seletor = document.getElementById("cameraModo"), botao = document.getElementById("resetarCamera");
  var canvas = document.getElementById("canvas");
  if (seletor) seletor.onchange = function (e) {
    definirModoCamera(e.target.value);
    if (typeof e.target.blur === "function") e.target.blur();
  };
  if (botao) botao.onclick = function () {
    resetarCamera();
    if (typeof botao.blur === "function") botao.blur();
  };
  if (canvas && typeof canvas.addEventListener === "function") {
    canvas.addEventListener("pointerdown", function (e) { iniciarArrasteCamera(canvas, e); });
    canvas.addEventListener("pointermove", moverCamera);
    canvas.addEventListener("pointerup", soltarPonteiroDaCamera);
    canvas.addEventListener("pointercancel", soltarPonteiroDaCamera);
    canvas.addEventListener("lostpointercapture", soltarPonteiroDaCamera);
    canvas.addEventListener("wheel", zoomDaCamera, { passive: false });
  }
  if (typeof window !== "undefined" && window && typeof window.addEventListener === "function") {
    window.addEventListener("blur", cancelarArrasteCamera);
  }
  refletirModoCamera();
  reaplicarCameraOrbita();
}

function fecharErro() {
  if (typeof dispensarAvisoRuntime === "function") dispensarAvisoRuntime();
  mostrar("");
}

function ligarControles() {
  document.getElementById("efeitos").onchange = function (e) {
    if (!naoSalvo() || confirm("Descartar as alterações não salvas?")) abrir(e.target.value);
    else e.target.value = ARQUIVO;
  };
  document.getElementById("novo").onclick = novo;
  document.getElementById("fecharErro").onclick = fecharErro;
  document.getElementById("fundo").onchange = function (e) {
    Module.ccall("stage_set_background", null, ["number"], [e.target.selectedIndex]);
  };
  document.getElementById("alvo").onchange = function (e) {
    Module.ccall("stage_set_target", null, ["number"], [e.target.selectedIndex]);
  };
  document.getElementById("salvar").onclick = salvar;
  document.getElementById("desfazer").onclick = ACOES_DE_TECLA.desfazer;
  document.getElementById("refazer").onclick = ACOES_DE_TECLA.refazer;
  var btnExportar = document.getElementById("exportar");
  if (btnExportar) btnExportar.onclick = exportarGodot;
  if (typeof ligarMarcoImpacto === "function") ligarMarcoImpacto();
  ligarMonitorCliques();
  ligarCameraOrbita();
  if (typeof document.addEventListener === "function") document.addEventListener("keydown", aoTeclar);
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
