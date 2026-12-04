var esquema = null;
var CURVAS_DE_PARTICULA = ["scale", "speed", "gravity"];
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

function confirmarValorPendente() {
  if (this.value !== this.defaultValue) this.dispatchEvent(new Event("change", { bubbles: true }));
}

function secaoDaCamada(camada, i) {
  var sec = document.createElement("details");
  sec.dataset.camada = i;
  sec.open = selecionada === i;
  sec.append(elemento("summary", camada.type, rotuloDaCamada(camada, i)));
  sec.ontoggle = function () {
    if (sec.open === (selecionada === i)) return;
    selecionar(sec.open ? i : -1, false);
  };
  return sec;
}

function abrirSecoes(i) {
  document.querySelectorAll("#campos details").forEach(function (sec) { sec.open = +sec.dataset.camada === i; });
}

function rolarAte(i) {
  var sec = document.querySelector('#campos details[data-camada="' + i + '"]');
  if (sec) sec.scrollIntoView({ block: "start" });
}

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

function expandirFaixa(e, valor) {
  var v = Number(valor);
  if (e.type !== "range" || !Number.isFinite(v)) return;
  if (v < +e.min) e.min = v;
  if (v > +e.max) e.max = v;
  var passo = +e.step;
  if (passo > 0 && Math.abs((v - +e.min) / passo - Math.round((v - +e.min) / passo)) > 1e-6) {
    e.step = "any";
  }
}

function entrada(tipo, spec, valor) {
  var e = document.createElement("input");
  e.type = tipo;
  e.min = spec.min;
  e.max = spec.max;
  e.step = spec.step;
  expandirFaixa(e, valor);
  e.value = valor;
  return e;
}

function ligarPar(s, n, aoMudar, lerAtual) {
  function aceitar(v) {
    aoMudar(v);
    var atual = lerAtual();
    expandirFaixa(s, atual);
    s.value = n.value = atual;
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

function trocar(camada, caminho, usarPadroes) {
  return function (v) { return editar(function () { definirCaminho(camada, caminho, v, usarPadroes); }); };
}

function trocarLeve(camada, chave) {
  return function (v) { return editarSemRemontar(function () { camada[chave] = v; }); };
}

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
  if (camada.type === "flipbook") campos.append(seletor("sheet", folhas, camada.sheet, trocar(camada, "sheet")));
  if (camada.type === "flipbook" || camada.type === "flash") {
    campos.append(entradaNumerica("frames", camada.frames, trocarLeve(camada, "frames")));
  }
  if (camada.type === "particles" || camada.type === "flipbook") {
    campos.append(seletor("blend", ["alpha", "add"], camada.blend || "alpha", trocar(camada, "blend")));
  }
  if (camada.type === "flash") campos.append(corDoFlash(camada));
  if (camada.type === "shader" || camada.type === "screen") {
    var semShader = camada.type === "screen" ? [""] : [];
    campos.append(seletor("shader", semShader.concat(shaders), camada.shader || "", function (v) {
      editar(function () { if (v) camada.shader = v; else delete camada.shader; delete camada.uniforms; });
    }));
  }
  if (camada.type === "trail") {
    campos.append(entradaNumerica("duration", camada.duration, trocar(camada, "duration"), "duração da fita (frames)"),
                  seletor("texture", [""].concat(folhas), camada.texture || "", function (v) {
                    editar(function () { if (v) camada.texture = v; else delete camada.texture; });
                  }));
  }
}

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

function valorDoCaminho(camada, caminho, padrao) {
  var v = caminho.split(".").reduce(function (o, k) { return o == null ? o : o[k]; }, camada);
  return v == null ? padrao : v;
}

function parametroPadrao(camada, chave) {
  var p = {};
  esquema[camada.type].forEach(function (s) {
    if (s.path.indexOf(chave + ".") === 0) p[s.path.slice(chave.length + 1)] = s.def;
  });
  return p;
}

function definirCaminho(camada, caminho, valor, usarPadroes) {
  var partes = caminho.split("."), grupo = partes.length === 2 ? partes[0] : null;
  var chave = partes[partes.length - 1], alvo = grupo ? camada[grupo] : camada;
  if (valor === undefined) {
    if (!alvo) return;
    delete alvo[chave];
    if (grupo && !Object.keys(alvo).length) delete camada[grupo];
  } else {
    if (!alvo && grupo) alvo = camada[grupo] = usarPadroes === false ? {} : parametroPadrao(camada, grupo);
    alvo[chave] = valor;
    if (caminho === "length") delete camada.length_seconds;
  }
}

function recusouRuntime() {
  var msg = erroDoRuntime(), recusou = /^set_(param|uniform)\(/.test(msg);
  if (typeof exibirErroRuntime === "function") {
    if (recusou) avisoDispensado = null;
    exibirErroRuntime(msg);
  } else mostrar(msg);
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

function ajustar(i, camada, caminho, v) {
  if (!camadaEditavel(i, camada) || !enviarParametro(i, caminho, v)) return;
  gravarAjuste(i, camada, function (c) { definirCaminho(c, caminho, v); });
}

function parametro(camada_i, camada, spec) {
  var ler = function () { return valorDoCaminho(camada, spec.path, spec.def); };
  var s = entrada("range", spec, ler()), n = entrada("number", spec, ler());
  ligarPar(s, n, function (v) { ajustar(camada_i, camada, spec.path, v); }, ler);
  var par = elemento("span", "par");
  par.append(s, n);
  return campo(spec.path, par, dicaDoCampo(camada.type, spec.path.split(".")[0]));
}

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
