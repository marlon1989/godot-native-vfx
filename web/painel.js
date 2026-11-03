// Painel do efeito aberto (objeto global `efeito`): campos do efeito, campos estruturais de cada camada,
// sliders gerados pelo esquema do runtime (vfx_schema_json), uniforms anotados, curva e gradiente.
// Slider e uniform são edições vivas: vão ao runtime e ao objeto; o resto é estrutural (editar/editarLeve, em app.js).
// shortcut: valor do JSON fora da faixa do slider aparece preso na faixa; melhorar com faixa que acompanha o valor.
var esquema = null;
var CURVAS_DE_PARTICULA = ["scale", "speed", "gravity"]; // life e angle não aceitam curva no parser

function montarPainel() {
  esquema = JSON.parse(Module.ccall("vfx_schema_json", "string", [], []));
  var campos = document.getElementById("campos");
  campos.innerHTML = "";
  camposDoEfeito(campos);
  efeito.layers.forEach(function (camada, i) {
    var titulo = document.createElement("h3");
    titulo.textContent = i + " · " + camada.type;
    campos.appendChild(titulo);
    camposEstruturais(camada, campos);
    (esquema[camada.type] || []).forEach(function (c) { campos.appendChild(slider(i, camada, c)); });
    if (camada.type === "shader") controlesShader(i, camada, campos);
    if (camada.type === "particles") curvaEGradiente(camada, campos);
  });
}

function campo(nome, controle) {
  var rotulo = document.createElement("label");
  rotulo.append(nome, controle);
  return rotulo;
}

function entradaNumerica(nome, valor, aoMudar) {
  var n = document.createElement("input");
  n.type = "number";
  n.value = valor;
  n.onchange = function () { aoMudar(+n.value); };
  return campo(nome, n);
}

function seletor(nome, opcoes, atual, aoMudar) {
  var s = document.createElement("select");
  (opcoes.indexOf(atual) < 0 ? opcoes.concat(atual) : opcoes).forEach(function (o) { s.append(new Option(o, o)); });
  s.value = atual;
  s.onchange = function () { aoMudar(s.value); };
  return campo(nome, s);
}

function camposDoEfeito(campos) {
  campos.append(
    entradaNumerica("duration", efeito.duration, function (v) { editar(function () { efeito.duration = v; }); }),
    entradaNumerica("seed", efeito.seed, function (v) { editarLeve(function () { efeito.seed = v; }); }));
}

// Muda um campo da camada e refaz o efeito (a timeline e o painel acompanham).
function trocar(camada, chave) {
  return function (v) { editar(function () { camada[chave] = v; }); };
}

function camposEstruturais(camada, campos) {
  if (camada.type === "flipbook") {
    campos.append(seletor("sheet", folhas, camada.sheet, trocar(camada, "sheet")),
                  entradaNumerica("frames", camada.frames, trocar(camada, "frames")),
                  seletor("blend", ["alpha", "add"], camada.blend || "alpha", trocar(camada, "blend")));
  }
  if (camada.type === "flash") {
    campos.append(entradaNumerica("frames", camada.frames, trocar(camada, "frames")), corDoFlash(camada));
  }
  if (camada.type === "shader") {
    campos.append(seletor("shader", shaders, camada.shader, function (v) {
      editar(function () { camada.shader = v; delete camada.uniforms; }); // os uniforms são do shader antigo
    }));
  }
}

function corDoFlash(camada) {
  var c = document.createElement("input");
  c.type = "color";
  c.value = camada.color.slice(0, 7);
  c.oninput = function () { editarLeve(function () { camada.color = c.value + camada.color.slice(7); }); };
  return campo("color", c);
}

// Parâmetro min/max omitido no JSON, com os padrões do parser (os mesmos do esquema).
function parametroPadrao(camada, chave) {
  var p = {};
  esquema[camada.type].forEach(function (s) {
    if (s.path.indexOf(chave + ".") === 0) p[s.path.slice(chave.length + 1)] = s.def;
  });
  return p;
}

function definirCaminho(camada, caminho, valor) {
  var partes = caminho.split(".");
  if (partes.length === 1) {
    camada[caminho] = valor;
    return;
  }
  if (!camada[partes[0]]) camada[partes[0]] = parametroPadrao(camada, partes[0]);
  camada[partes[0]][partes[1]] = valor;
}

function curvaEGradiente(camada, campos) {
  CURVAS_DE_PARTICULA.forEach(function (chave) { campos.appendChild(blocoCurva(camada, chave)); });
  campos.appendChild(blocoGradiente(camada));
}

function blocoCurva(camada, chave) {
  var bloco = document.createElement("div"), p = camada[chave];
  bloco.append(chave + ".curve");
  if (p && p.curve) {
    bloco.append(montarCurva(p.curve, function (nova) { editarLeve(function () { p.curve = nova; }); }),
                 botaoDo("remover curva", function () { delete p.curve; }));
  } else {
    bloco.append(botaoDo("adicionar curva", function () {
      if (!camada[chave]) camada[chave] = parametroPadrao(camada, chave);
      camada[chave].curve = [[0, 1], [1, 1]];
    }));
  }
  return bloco;
}

function blocoGradiente(camada) {
  var bloco = document.createElement("div"), g = camada.color && camada.color.gradient;
  bloco.append("color.gradient");
  if (g) {
    bloco.append(montarGradiente(g, function (nova) { editarLeve(function () { camada.color.gradient = nova; }); }),
                 botaoDo("remover gradiente", function () { delete camada.color; }));
  } else {
    bloco.append(botaoDo("adicionar gradiente", function () {
      camada.color = { gradient: [[0, "#ffffff"], [1, "#ffffff"]] };
    }));
  }
  return bloco;
}

function botaoDo(texto, mudanca) {
  var b = document.createElement("button");
  b.textContent = texto;
  b.onclick = function () { editar(mudanca); };
  return b;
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

// Os floats vão como bytes (ccall "array" copia para a pilha do wasm); aceito pelo runtime, o objeto acompanha.
function enviarUniform(camada_i, nome, v) {
  var bytes = new Uint8Array(new Float32Array(v).buffer);
  Module.ccall("vfx_set_uniform", null, ["number", "string", "array", "number"], [camada_i, nome, bytes, v.length]);
  var erro = Module.ccall("vfx_last_error", "string", [], []);
  mostrar(erro);
  if (erro) return;
  var camada = efeito.layers[camada_i];
  camada.uniforms = camada.uniforms || {};
  camada.uniforms[nome] = v.length === 1 ? v[0] : v;
  atualizarMarcador();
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
    else definirCaminho(camada, c.path, +s.value);
    anterior = v.textContent = s.value;
    atualizarMarcador();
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
