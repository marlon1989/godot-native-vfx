function controlesShader(i, camada, campos) {
  var anotacoes = JSON.parse(Module.ccall("vfx_shader_uniforms_json", "string", ["number"], [i]));
  anotacoes.forEach(function (a) {
    if (a.active === false) return;
    if (efeito.layers[i].type === "particles3d" && camada.shader !== "godot_shield" &&
        !(a.name in (camada.uniforms || {}))) return;
    campos.appendChild(controleUniform(i, camada, a));
  });
}

var DICAS_ESCUDO = {
  GridScroll: "períodos verticais por ciclo (+ sobe)",
  GridIntensity: "brilho das linhas da grade",
  CellIntensity: "brilho das células ativas",
  HitX: "alvo horizontal (+ direita)",
  HitY: "alvo vertical (+ baixo)",
  WaveWidth: "largura da onda em unidades locais",
  WaveSpeed: "ondas por ciclo",
  WaveIntensity: "brilho da onda",
};

function controleUniform(i, camada, a) {
  var alvo = { camada: camada, shader: camada.shader };
  if (a.type === "color") {
    var c = document.createElement("input");
    c.type = "color";
    c.value = paraHex(Array.isArray(camada.uniforms && camada.uniforms[a.name]) ? camada.uniforms[a.name] : [0, 0, 0]);
    c.oninput = function () { enviarUniform(i, a.name, deHex(c.value), alvo); };
    return campo(a.name, c, "cor");
  }
  var spec = { min: a.min, max: a.max, step: (a.max - a.min) / 100 };
  var escudo = camada.shader === "godot_shield";
  if (camada.shader === "godot_phase_mask" && a.name === "Turns") spec.step = 0.001;
  if (escudo && (a.name === "GridScroll" || a.name === "WaveSpeed")) spec.step = 1;
  var ler = function () {
    var v = (camada.uniforms || {})[a.name];
    return v == null ? 0 : [].concat(v)[0];
  };
  var s = entrada("range", spec, ler()), n = entrada("number", spec, ler());
  ligarPar(s, n, function (v) {
    if (escudo) v = Math.min(a.max, Math.max(a.min, spec.step === 1 ? Math.round(v) : v));
    enviarUniform(i, a.name, [v], alvo);
  }, ler);
  var par = elemento("span", "par");
  par.append(s, n);
  return campo(a.name, par, (escudo && DICAS_ESCUDO[a.name]) || "faixa " + a.min + " a " + a.max);
}

function paraHex(rgb) {
  return "#" + rgb.slice(0, 3).map(function (x) {
    return ("0" + Math.round(Math.min(Math.max(x, 0), 1) * 255).toString(16)).slice(-2);
  }).join("");
}

function deHex(hex) {
  return [1, 3, 5].map(function (k) { return parseInt(hex.substr(k, 2), 16) / 255; });
}

function alvoUniform(camada) {
  return camada && camada.type === "particles3d" ? camada.material : camada;
}

function enviarUniform(camada_i, nome, v, alvo) {
  if (efeitoDoPainel && efeito !== efeitoDoPainel) return;
  if (!(camada_i >= 0 && camada_i < efeito.layers.length)) return;
  var camada = alvoUniform(efeito.layers[camada_i]);
  if (!camada || (alvo && (alvo.camada !== camada || alvo.shader !== camada.shader))) return;
  var bytes = new Uint8Array(new Float32Array(v).buffer);
  Module.ccall("vfx_set_uniform", null, ["number", "string", "array", "number"], [camada_i, nome, bytes, v.length]);
  if (recusouRuntime()) return;
  antesDaEdicaoViva();
  definirUniform(camada, nome, v);
  guardarViva(camada_i, function (c) { definirUniform(alvoUniform(c), nome, v); });
  atualizarMarcador();
}

function definirUniform(camada, nome, v) {
  camada.uniforms = camada.uniforms || {};
  camada.uniforms[nome] = v.length === 1 ? v[0] : v;
}

function marcarCampo(msg) {
  document.querySelectorAll("#campos .erro-campo").forEach(function (el) {
    el.classList.remove("erro-campo");
    el.removeAttribute("title");
  });
  var alvo = campoDoErro(msg);
  if (!alvo) return;
  document.querySelectorAll("#campos [data-campo]").forEach(function (el) {
    if (el.dataset.campo !== alvo.campo || camadaDe(el) !== alvo.camada) return;
    el.classList.add("erro-campo");
    el.title = formatarErroUI(msg);
  });
}

function camadaDe(el) {
  var sec = el.closest("details");
  return sec ? +sec.dataset.camada : null;
}

function limparTira() {
  var img = document.getElementById("tira");
  var url = img.src;
  if (!url) return;
  if (url.startsWith("blob:")) URL.revokeObjectURL(url);
  img.removeAttribute("src");
}

document.getElementById("fecharTira").onclick = limparTira;
document.getElementById("capturar").onclick = function () {
  var n = Module.ccall("vfx_capture_strip", "number", ["number", "number"], [12, 1]);
  if (!n) return mostrar("captura falhou");
  var ptr = Module.ccall("vfx_strip_png", "number", [], []);
  var img = document.getElementById("tira");
  limparTira();
  img.src = URL.createObjectURL(new Blob([Module.HEAPU8.slice(ptr, ptr + n)], { type: "image/png" }));
  var painel = document.getElementById("painel");
  if (painel) painel.scrollTop = 0;
};
