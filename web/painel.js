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
  });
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
