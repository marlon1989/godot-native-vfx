// Painel gerado pelo esquema do runtime (vfx_schema_json): um slider por campo de cada camada.
// shortcut: valor do JSON fora da faixa do slider aparece preso na faixa; nada é salvo (Fase 4).
function montarPainel(texto) {
  var esquema = JSON.parse(Module.ccall("vfx_schema_json", "string", [], []));
  var campos = document.getElementById("campos");
  campos.innerHTML = "";
  JSON.parse(texto).layers.forEach(function (camada, i) {
    var titulo = document.createElement("h3");
    titulo.textContent = i + " · " + camada.type;
    campos.appendChild(titulo);
    (esquema[camada.type] || []).forEach(function (c) { campos.appendChild(slider(i, camada, c)); });
    if (camada.type === "shader") controlesShader(i, camada, campos);
  });
}

// Uniforms anotados no .fs: @range vira slider, @color vira seletor de cor (vec3 de 0 a 1).
// shortcut: uniform anotado que o driver eliminou (não usado) ganha controle que não faz nada; melhorar checando GetShaderLocation.
function controlesShader(i, camada, campos) {
  var anotacoes = JSON.parse(Module.ccall("vfx_shader_uniforms_json", "string", ["number"], [i]));
  anotacoes.forEach(function (a) {
    var atual = (camada.uniforms || {})[a.name];
    var rotulo = document.createElement("label");
    var c = document.createElement("input");
    var v = document.createElement("span");
    if (a.type === "color") {
      c.type = "color";
      c.value = paraHex(Array.isArray(atual) ? atual : [0, 0, 0]); // fora do JSON a GPU tem 0
      c.oninput = function () { enviarUniform(i, a.name, deHex(c.value)); };
    } else {
      c.type = "range";
      c.min = a.min;
      c.max = a.max;
      c.step = (a.max - a.min) / 100;
      c.value = atual == null ? 0 : [].concat(atual)[0]; // fora do JSON a GPU tem 0; o slider prende na faixa
      v.textContent = c.value;
      c.oninput = function () { v.textContent = c.value; enviarUniform(i, a.name, [+c.value]); };
    }
    rotulo.append(a.name, c, v);
    campos.appendChild(rotulo);
  });
}

function paraHex(rgb) {
  return "#" + rgb.slice(0, 3).map(function (x) {
    return ("0" + Math.round(Math.min(Math.max(x, 0), 1) * 255).toString(16)).slice(-2);
  }).join("");
}

function deHex(hex) {
  return [1, 3, 5].map(function (k) { return parseInt(hex.substr(k, 2), 16) / 255; });
}

// Os floats vão como bytes (ccall "array" copia para a pilha do wasm).
function enviarUniform(camada_i, nome, v) {
  var bytes = new Uint8Array(new Float32Array(v).buffer);
  Module.ccall("vfx_set_uniform", null, ["number", "string", "array", "number"], [camada_i, nome, bytes, v.length]);
  mostrar(Module.ccall("vfx_last_error", "string", [], []));
}

function slider(camada_i, camada, c) {
  var valor = c.path.split(".").reduce(function (o, k) { return o == null ? o : o[k]; }, camada);
  var rotulo = document.createElement("label");
  var s = document.createElement("input");
  var v = document.createElement("span");
  s.type = "range";
  s.min = c.min;
  s.max = c.max;
  s.step = c.step;
  s.value = v.textContent = valor == null ? c.def : valor;
  var anterior = s.value;
  s.oninput = function () {
    Module.ccall("vfx_set_param", null, ["number", "string", "number"], [camada_i, c.path, +s.value]);
    var erro = Module.ccall("vfx_last_error", "string", [], []);
    mostrar(erro);
    if (erro) s.value = anterior; // o runtime recusou: o slider volta ao valor que vale
    anterior = v.textContent = s.value;
  };
  rotulo.append(c.path, s, v);
  return rotulo;
}

document.getElementById("capturar").onclick = function () {
  var n = Module.ccall("vfx_capture_strip", "number", ["number"], [12]);
  if (!n) return mostrar("captura falhou");
  var ptr = Module.ccall("vfx_strip_png", "number", [], []);
  var img = document.getElementById("tira");
  URL.revokeObjectURL(img.src);
  img.src = URL.createObjectURL(new Blob([Module.HEAPU8.slice(ptr, ptr + n)], { type: "image/png" }));
};
