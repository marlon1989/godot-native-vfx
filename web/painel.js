// Painel do efeito aberto (objeto global `efeito`): uma seção recolhível por camada, com campos estruturais,
// sliders gerados pelo esquema do runtime (vfx_schema_json), uniforms anotados, curva e gradiente.
// Slider e uniform são edições vivas: vão ao runtime e ao objeto; o resto é estrutural (editar/editarLeve, em app.js).
// shortcut: valor do JSON fora da faixa do slider aparece preso na faixa; melhorar com faixa que acompanha o valor.
var esquema = null;
var CURVAS_DE_PARTICULA = ["scale", "speed", "gravity"]; // life e angle não aceitam curva no parser
// Dica de cada parâmetro: a unidade que o runtime usa (o esquema não traz unidades).
var DICAS = {
  x: "deslocamento horizontal em px", y: "deslocamento vertical em px",
  life: "vida em frames", speed: "velocidade em px/s", angle: "ângulo em graus", gravity: "gravidade em px/s²",
  scale: "escala (1 = original)", rate: "partículas por segundo", burst: "partículas no disparo inicial",
  max_particles: "limite de partículas vivas", fps: "quadros por segundo", rotation: "rotação em graus",
  intensity: "intensidade (1 = normal)", width: "largura em px (na cabeça)", velocity: "velocidade em px/s",
  amplitude: "deslocamento inicial em px", decay: "fração perdida por quadro",
  amount: "partículas por ciclo", explosiveness: "0 = nascem espalhadas no ciclo, 1 = todas de uma vez",
  randomness: "aleatoriedade do instante de nascimento", life_random: "variação aleatória da vida",
  spread: "meio-ângulo do cone em graus", radial_accel: "aceleração radial (afasta/atrai do emissor)",
  damping: "freio da velocidade", length: "segmentos guardados na fita",
};
var DICAS_3D = { speed: "velocidade em m/s", radial_accel: "aceleração radial em m/s² (afasta/atrai)" };

function dicaDoCampo(tipo, base) {
  return (tipo === "particles3d" && DICAS_3D[base]) || DICAS[base];
}

// Refaz o painel mantendo a rolagem: uma edição estrutural não deve jogar o usuário para o topo.
function montarPainel(opcoes) {
  esquema = JSON.parse(Module.ccall("vfx_schema_json", "string", [], []));
  var campos = document.getElementById("campos"), painel = document.getElementById("painel");
  var rolagem = painel.scrollTop;
  var ativo = document.activeElement, foco;
  if (ativo && campos.contains(ativo)) {
    if (opcoes && opcoes.preservarFoco) foco = capturarFoco(ativo);
    ativo.removeEventListener("blur", confirmarValorPendente);
  }
  campos.innerHTML = "";
  camposDoEfeito(campos);
  efeito.layers.forEach(function (camada, i) {
    var sec = secaoDaCamada(camada, i);
    camposEstruturais(camada, sec);
    controlesDoEsquema(i, camada, esquema[camada.type] || []).forEach(function (no) { sec.append(no); });
    if (camada.type === "shader" || (camada.type === "screen" && camada.shader)) controlesShader(i, camada, sec);
    if (camada.type === "particles") curvaEGradiente(camada, sec);
    if (camada.type === "trail") sec.append(blocoGradiente(camada));
    if (typeof campos3d === "function") campos3d(i, camada, sec);
    campos.append(sec);
  });
  painel.scrollTop = rolagem;
  if (foco) restaurarFoco(campos, foco);
}

function capturarFoco(ativo) {
  var rotulo = ativo.closest("[data-campo]"), campo = rotulo && rotulo.dataset.campo;
  if (!campo && ativo.dataset && ativo.dataset.focoCampo) campo = ativo.dataset.focoCampo;
  if (!campo) return null;
  var tag = ativo.tagName, tipo = ativo.type;
  var pendente = digitando({ tag: tag, tipo: tipo }) && ativo.value !== ativo.defaultValue;
  return {
    camada: camadaDe(rotulo || ativo), campo: campo, tag: tag, tipo: tipo,
    valorPendente: pendente ? ativo.value : undefined,
    selectionStart: ativo.selectionStart, selectionEnd: ativo.selectionEnd,
  };
}

function alvoFoco(campos, foco) {
  var rotulo = Array.from(campos.querySelectorAll("[data-campo]")).find(function (el) {
    return el.dataset.campo === foco.campo && camadaDe(el) === foco.camada;
  });
  var emRotulo = rotulo && Array.from(rotulo.querySelectorAll(foco.tag)).find(function (el) { return el.type === foco.tipo; });
  if (emRotulo) return emRotulo;
  return Array.from(campos.querySelectorAll("[data-foco-campo]")).find(function (el) {
    return el.dataset.focoCampo === foco.campo && camadaDe(el) === foco.camada && el.tagName === foco.tag && el.type === foco.tipo;
  });
}

function restaurarFoco(campos, foco) {
  var novo = alvoFoco(campos, foco);
  if (!novo) return;
  novo.focus({ preventScroll: true });
  if (foco.valorPendente !== undefined) {
    novo.value = foco.valorPendente;
    novo.addEventListener("blur", confirmarValorPendente, { once: true });
  }
  if (typeof foco.selectionStart === "number") novo.setSelectionRange(foco.selectionStart, foco.selectionEnd);
}

// A atribuição de value não marca o controle novo como editado pelo usuário.
function confirmarValorPendente() {
  if (this.value !== this.defaultValue) this.dispatchEvent(new Event("change", { bubbles: true }));
}

// Seção de uma camada: o resumo tem a cor do tipo (a da barra). Abrir o resumo seleciona a camada (sem rolar);
// fechar a selecionada deixa nenhuma selecionada.
function secaoDaCamada(camada, i) {
  var sec = document.createElement("details");
  sec.dataset.camada = i;
  sec.open = selecionada === i;
  sec.append(elemento("summary", camada.type, rotuloDaCamada(camada, i)));
  sec.ontoggle = function () {
    if (sec.open === (selecionada === i)) return; // já reflete a seleção (a abertura veio do próprio código)
    selecionar(sec.open ? i : -1, false);
  };
  return sec;
}

// Só a seção da camada i fica aberta.
function abrirSecoes(i) {
  document.querySelectorAll("#campos details").forEach(function (sec) { sec.open = +sec.dataset.camada === i; });
}

// Rola o painel até a seção da camada i.
function rolarAte(i) {
  var sec = document.querySelector('#campos details[data-camada="' + i + '"]');
  if (sec) sec.scrollIntoView({ block: "start" });
}

// Rótulo de um campo: o nome (e a dica, em texto pequeno) à esquerda do controle.
function campo(nome, controle, dica) {
  var rotulo = document.createElement("label");
  rotulo.dataset.campo = nome;
  rotulo.append(nomeDoCampo(nome, dica), controle);
  return rotulo;
}

function nomeDoCampo(nome, dica) {
  var n = elemento("span", "nome", nome);
  if (dica) n.append(elemento("small", "", dica));
  return n;
}

// Entrada de número ou de slider com a faixa do esquema.
function entrada(tipo, spec, valor) {
  var e = document.createElement("input");
  e.type = tipo;
  e.min = spec.min;
  e.max = spec.max;
  e.step = spec.step;
  e.value = valor;
  return e;
}

// Slider e número editável sincronizados. aoMudar(v) tenta a mudança; depois os dois mostram o que o objeto guarda
// (lerAtual): se o runtime recusou, o valor anterior; se o valor foi limitado, o limite.
function ligarPar(s, n, aoMudar, lerAtual) {
  function aceitar(v) {
    aoMudar(v);
    s.value = n.value = lerAtual();
    n.defaultValue = n.value;
  }
  s.oninput = function () { aceitar(+s.value); };
  n.defaultValue = n.value;
  n.onchange = function () { aceitar(+n.value); };
}

function entradaNumerica(nome, valor, aoMudar, dica) {
  var n = document.createElement("input");
  n.type = "number";
  n.value = valor;
  n.defaultValue = n.value;
  n.onchange = function () { n.defaultValue = n.value; aoMudar(+n.value); };
  return campo(nome, n, dica);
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
    entradaNumerica("duration", efeito.duration, function (v) { editar(function () { efeito.duration = v; }); }, "frames"),
    entradaNumerica("seed", efeito.seed, function (v) { editarLeve(function () { efeito.seed = v; }); }, "semente"));
}

// Muda um campo da camada e refaz o efeito (a timeline e o painel acompanham).
function trocar(camada, chave) {
  return function (v) { return editar(function () { camada[chave] = v; }); };
}

// Fim da camada em frames (todo tipo): vazio = nunca. O texto vai a fimDigitado; se o parser recusar, o campo fica marcado.
function campoFim(camada) {
  var n = document.createElement("input");
  n.type = "number";
  n.placeholder = "nunca";
  n.value = camada.end === undefined ? "" : camada.end;
  n.defaultValue = n.value;
  n.onchange = function () { n.defaultValue = n.value; editar(function () { fimDigitado(camada, n.value); }); };
  return campo("end", n, "quadro em que a camada para (vazio = nunca)");
}

function campoNome(camada) {
  var n = document.createElement("input");
  n.type = "text";
  n.defaultValue = n.value = camada.name || "";
  n.onchange = function () {
    var texto = n.defaultValue = n.value;
    return editar(function () { nomeDigitado(camada, texto); });
  };
  return campo("name", n);
}

function campoInicio(camada) {
  var n = entrada("number", { min: 0, max: 1e6, step: 1 }, camada.start || 0);
  var mudar = trocar(camada, "start");
  n.defaultValue = n.value;
  n.onchange = function () { n.defaultValue = n.value; return mudar(+n.value); };
  return campo("start", n, "quadro em que a camada começa");
}

// Seguir o movimento (camadas 3D). Marcado quando a chave falta: é o padrão do parser.
function campoSeguir(camada) {
  var c = document.createElement("input");
  c.type = "checkbox";
  c.checked = camada.follow !== false;
  c.onchange = function () { editar(function () { definirSeguir(camada, c.checked); }); };
  return campo("follow", c, "anda com motion.velocity");
}

function camposEstruturais(camada, campos) {
  campos.append(campoNome(camada), campoInicio(camada), campoFim(camada));
  if (temSeguir(camada.type)) campos.append(campoSeguir(camada));
  if (camada.type === "particles") campos.append(seletor("blend", ["alpha", "add"], camada.blend || "alpha", trocar(camada, "blend")));
  if (camada.type === "flipbook") {
    campos.append(seletor("sheet", folhas, camada.sheet, trocar(camada, "sheet")),
                  entradaNumerica("frames", camada.frames, trocar(camada, "frames")),
                  seletor("blend", ["alpha", "add"], camada.blend || "alpha", trocar(camada, "blend")));
  }
  if (camada.type === "flash") {
    campos.append(entradaNumerica("frames", camada.frames, trocar(camada, "frames")), corDoFlash(camada));
  }
  if (camada.type === "shader" || camada.type === "screen") {
    var semShader = camada.type === "screen" ? [""] : []; // a tela pode não ter shader (só shake); "" = nenhum
    campos.append(seletor("shader", semShader.concat(shaders), camada.shader || "", function (v) {
      editar(function () { if (v) camada.shader = v; else delete camada.shader; delete camada.uniforms; }); // uniforms são do shader antigo
    }));
  }
  if (camada.type === "trail") {
    campos.append(entradaNumerica("duration", camada.duration, trocar(camada, "duration"), "duração da fita (frames)"),
                  seletor("texture", [""].concat(folhas), camada.texture || "", function (v) {
                    editar(function () { if (v) camada.texture = v; else delete camada.texture; }); // "" = sem textura
                  }));
  }
}

// Cor com seletor nativo e alfa num slider à parte (0 a 255, como o hex de 8 dígitos).
function corDoFlash(camada) {
  var spec = { min: 0, max: 255, step: 1 }, c = document.createElement("input");
  var lerAlfa = function () { return paraRgba(camada.color)[3]; };
  var s = entrada("range", spec, lerAlfa()), n = entrada("number", spec, lerAlfa());
  function gravar(alfa) {
    var rgb = paraRgba(c.value).slice(0, 3), a = Math.min(Math.max(Math.round(alfa), 0), 255);
    editarLeve(function () { camada.color = deRgba(rgb.concat([a])); });
  }
  c.type = "color";
  c.value = deRgba(paraRgba(camada.color).slice(0, 3));
  c.oninput = function () { gravar(lerAlfa()); };
  ligarPar(s, n, gravar, lerAlfa);
  var par = elemento("span", "par");
  par.append(c, s, n);
  return campo("color", par, "cor e alfa");
}

// Valor do parâmetro no objeto (ex.: "life.min"), ou o padrão do esquema se o JSON omitir.
function valorDoCaminho(camada, caminho, padrao) {
  var v = caminho.split(".").reduce(function (o, k) { return o == null ? o : o[k]; }, camada);
  return v == null ? padrao : v;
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
    if (caminho === "length") delete camada.length_seconds; // senão vfx_load_json prefere length_seconds ao length editado
    return;
  }
  if (!camada[partes[0]]) camada[partes[0]] = parametroPadrao(camada, partes[0]);
  camada[partes[0]][partes[1]] = valor;
}

// Depois de set_param/set_uniform: recusa é a mensagem que o runtime dá ao recusar (começa com o nome da chamada).
// Aviso de degradação (alvo float incompleto) fica na barra sem contar como recusa, e uma recusa repetida conta.
// Comparar com a barra de antes não serve: uma recusa antiga que ainda está lá pareceria o aviso que volta.
function recusouRuntime() {
  var msg = erroDoRuntime(), recusou = /^set_(param|uniform)\(/.test(msg);
  mostrar(msg);
  return recusou;
}

function camadaEditavel(i, camada) {
  return !!camada && (!efeitoDoPainel || efeito === efeitoDoPainel) && camada === efeito.layers[i];
}

function enviarParametro(i, caminho, v) {
  Module.ccall("vfx_set_param", null, ["number", "string", "number"], [i, caminho, v]);
  return !recusouRuntime();
}

function gravarAjuste(i, camada, gravar) {
  antesDaEdicaoViva();
  gravar(camada);
  guardarViva(i, gravar);
  atualizarMarcador();
}

// Se o runtime recusar, a mensagem fica na barra e o objeto não muda.
function ajustar(i, camada, caminho, v) {
  if (!camadaEditavel(i, camada) || !enviarParametro(i, caminho, v)) return;
  gravarAjuste(i, camada, function (c) { definirCaminho(c, caminho, v); });
}

// Um parâmetro: slider e número editável, com a dica da unidade.
function parametro(camada_i, camada, spec) {
  var ler = function () { return valorDoCaminho(camada, spec.path, spec.def); };
  var s = entrada("range", spec, ler()), n = entrada("number", spec, ler());
  ligarPar(s, n, function (v) { ajustar(camada_i, camada, spec.path, v); }, ler);
  var par = elemento("span", "par");
  par.append(s, n);
  return campo(spec.path, par, dicaDoCampo(camada.type, spec.path.split(".")[0]));
}

// Controles dos parâmetros de uma camada: min e max de um mesmo parâmetro viram uma faixa.
function controlesDoEsquema(camada_i, camada, specs) {
  return agruparFaixas(specs).map(function (item) {
    return Array.isArray(item) ? faixa(camada_i, camada, item[0], item[1]) : parametro(camada_i, camada, item);
  });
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

// Gradiente da camada: `color.gradient` nas partículas, `gradient` no rastro (0 = cabeça, 1 = cauda).
function lerGradiente(camada) {
  return camada.type === "trail" ? camada.gradient : camada.color && camada.color.gradient;
}

function gravarGradiente(camada, g) {
  if (camada.type === "trail") camada.gradient = g;
  else camada.color = { gradient: g };
}

function removerGradiente(camada) {
  if (camada.type === "trail") delete camada.gradient;
  else delete camada.color;
}

function blocoGradiente(camada) {
  var bloco = document.createElement("div"), g = lerGradiente(camada);
  bloco.append(camada.type === "trail" ? "gradient (0 = cabeça, 1 = cauda)" : "color.gradient");
  if (g) {
    bloco.append(montarGradiente(g, function (nova) { editarLeve(function () { gravarGradiente(camada, nova); }); }),
                 botaoDo("remover gradiente", function () { removerGradiente(camada); }));
  } else {
    bloco.append(botaoDo("adicionar gradiente", function () { gravarGradiente(camada, [[0, "#ffffff"], [1, "#ffffff"]]); }));
  }
  return bloco;
}

function botaoDo(texto, mudanca) {
  var b = document.createElement("button");
  b.textContent = texto;
  b.onclick = function () { editar(mudanca); };
  return b;
}

// Uniforms anotados no .fs: @range vira slider com número, @color vira seletor de cor (vec3 de 0 a 1).
// shortcut: uniform anotado que o driver eliminou (não usado) ganha controle que não faz nada; melhorar checando GetShaderLocation.
function controlesShader(i, camada, campos) {
  var anotacoes = JSON.parse(Module.ccall("vfx_shader_uniforms_json", "string", ["number"], [i]));
  anotacoes.forEach(function (a) { campos.appendChild(controleUniform(i, camada, a)); });
}

function controleUniform(i, camada, a) {
  var alvo = { camada: camada, shader: camada.shader }; // o shader pode mudar na mesma camada antes de remontar o painel
  if (a.type === "color") {
    var c = document.createElement("input");
    c.type = "color";
    c.value = paraHex(Array.isArray(camada.uniforms && camada.uniforms[a.name]) ? camada.uniforms[a.name] : [0, 0, 0]); // fora do JSON a GPU tem 0
    c.oninput = function () { enviarUniform(i, a.name, deHex(c.value), alvo); };
    return campo(a.name, c, "cor");
  }
  var spec = { min: a.min, max: a.max, step: (a.max - a.min) / 100 };
  var ler = function () {
    var v = (camada.uniforms || {})[a.name];
    return v == null ? 0 : [].concat(v)[0]; // fora do JSON a GPU tem 0; o slider prende na faixa
  };
  var s = entrada("range", spec, ler()), n = entrada("number", spec, ler());
  ligarPar(s, n, function (v) { enviarUniform(i, a.name, [v], alvo); }, ler);
  var par = elemento("span", "par");
  par.append(s, n);
  return campo(a.name, par, "faixa " + a.min + " a " + a.max);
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
function enviarUniform(camada_i, nome, v, alvo) {
  if (efeitoDoPainel && efeito !== efeitoDoPainel) return; // abrir em voo: a camada é do efeito de antes
  if (!(camada_i >= 0 && camada_i < efeito.layers.length)) return;
  var camada = efeito.layers[camada_i];
  if (!camada || (alvo && (alvo.camada !== camada || alvo.shader !== camada.shader))) return;
  var bytes = new Uint8Array(new Float32Array(v).buffer);
  Module.ccall("vfx_set_uniform", null, ["number", "string", "array", "number"], [camada_i, nome, bytes, v.length]);
  if (recusouRuntime()) return;
  antesDaEdicaoViva();
  definirUniform(camada, nome, v);
  guardarViva(camada_i, function (c) { definirUniform(c, nome, v); });
  atualizarMarcador();
}

function definirUniform(camada, nome, v) {
  camada.uniforms = camada.uniforms || {};
  camada.uniforms[nome] = v.length === 1 ? v[0] : v;
}

// Marca o campo que a mensagem do runtime cita (borda vermelha e a mensagem no título). Sem campo, desmarca tudo.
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

// Índice da camada da seção que contém o elemento, ou null se ele é um campo da raiz.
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
