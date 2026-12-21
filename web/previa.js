function unidadesPrevia(modo, largura, dpr) {
  if (modo === "auto") return Math.max(40, Math.min(120, Math.ceil(largura * dpr / 16)));
  if (modo === "pixel" || modo === "360") return 40;
  return modo === "1080" ? 120 : 80;
}

function atualizarPrevia() {
  if (!Module.canvas) return;
  var seletor = document.getElementById("qualidade"), canvas = Module.canvas;
  var pixel = document.getElementById("pixel2d");
  pixel.disabled = CameraOrbita.temCamada3d(efeito);
  if (pixel.disabled && seletor.value === "pixel") seletor.value = "720";
  var modo = seletor.value;
  var unidades = unidadesPrevia(modo, canvas.getBoundingClientRect().width, window.devicePixelRatio || 1);
  canvas.classList.toggle("pixel", modo === "pixel");
  Module.ccall("vfx_preview_size", null, ["number", "number"], [unidades, modo === "ssaa" ? 1 : 0]);
}

function ligarPrevia() {
  if (!Module.canvas) return;
  var seletor = document.getElementById("qualidade"), timer;
  function ajustar() {
    if (seletor.value !== "auto") return;
    clearTimeout(timer);
    timer = setTimeout(atualizarPrevia, 150);
  }
  function observarDensidade() {
    var media = window.matchMedia("(resolution: " + window.devicePixelRatio + "dppx)");
    media.addEventListener("change", function () { ajustar(); observarDensidade(); }, { once: true });
  }
  seletor.onchange = function () { atualizarPrevia(); seletor.blur(); };
  new ResizeObserver(ajustar).observe(Module.canvas);
  observarDensidade();
  atualizarPrevia();
}

if (typeof module !== "undefined") module.exports = unidadesPrevia;
