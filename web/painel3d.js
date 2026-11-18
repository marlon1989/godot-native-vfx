// Campos 3D fora do esquema de parâmetros escalares. As mudanças passam pela fila do painel.
var LIMITE_CAMPO_3D = 1e6;
var PRIORIDADE_3D = { min: -128, max: 127, step: 1 };
var POSITIVO_3D = { min: 0, max: LIMITE_CAMPO_3D, step: "any" };
var NUMERO_3D = { min: -LIMITE_CAMPO_3D, max: LIMITE_CAMPO_3D, step: "any" };

function gravarCampo3d(camada, caminho, valor) {
  var partes = caminho.split(".");
  var grupo = partes.length === 2 ? partes[0] : null;
  var chave = partes[partes.length - 1];
  if (valor !== undefined) {
    var alvo = grupo ? (camada[grupo] || (camada[grupo] = {})) : camada;
    alvo[chave] = valor;
  } else if (!grupo) {
    delete camada[chave];
  } else if (camada[grupo]) {
    delete camada[grupo][chave];
    if (!Object.keys(camada[grupo]).length) delete camada[grupo];
  }
}

function trocar3d(camada, caminho) {
  return function (v) {
    return editar(function () { gravarCampo3d(camada, caminho, v); });
  };
}

function numero3d(nome, spec, valor, gravar) {
  var n = entrada("number", spec, valor);
  n.defaultValue = n.value;
  n.onchange = function () {
    var texto = n.defaultValue = n.value, v = Number(texto);
    return editar(function () {
      if (!texto || !Number.isFinite(v) || v < spec.min || v > spec.max ||
          (spec.step === 1 && !Number.isInteger(v))) {
        throw new Error("campo " + nome + " fora da faixa");
      }
      gravar(v);
    });
  };
  return campo(nome, n);
}

function vetor3d(camada, caminho, padrao, spec) {
  var atual = valorDoCaminho(camada, caminho, padrao);
  var eixos = caminho === "color" ? "rgba" : "xyz";
  return atual.map(function (v, k) {
    return numero3d(caminho + "." + eixos[k], spec, v, function (novo) {
      var vetor = valorDoCaminho(camada, caminho, padrao).slice();
      vetor[k] = novo;
      // O parser testa o comprimento ao quadrado em float.
      if (caminho === "direction" && !vetor.some(function (x) { return Math.fround(Math.fround(x) ** 2) > 0; })) {
        throw new Error("campo direction." + eixos[k] + " deve deixar a direção diferente de zero");
      }
      gravarCampo3d(camada, caminho, vetor);
    });
  });
}

function caixa3d(camada, chave) {
  var c = document.createElement("input"), mudar = trocar(camada, chave);
  c.type = "checkbox";
  c.checked = camada[chave] === true;
  c.onchange = function () { return mudar(c.checked); };
  return campo(chave, c);
}

function textura3d(camada, caminho) {
  var mudar = trocar3d(camada, caminho);
  var rotulo = seletor(caminho, [""].concat(texturas3d), valorDoCaminho(camada, caminho, ""), function (v) {
    return mudar(v || undefined);
  });
  rotulo.lastChild.options[0].textContent = "sem textura";
  return rotulo;
}

function blocoAparencia3d(camada, chave, padrao) {
  var bloco = document.createElement("div"), titulo = elemento("span", "nome", chave);
  var montar = chave === "color_ramp" ? montarGradiente : montarCurva;
  titulo.dataset.campo = chave;
  bloco.append(titulo);
  if (camada[chave]) {
    bloco.append(montar(camada[chave], function (nova) {
      editarLeve(function () { camada[chave] = nova; });
    }), botaoDo("remover " + chave, function () { delete camada[chave]; }));
  } else {
    bloco.append(botaoDo("adicionar " + chave, function () { camada[chave] = padrao; }));
  }
  return bloco;
}

function material3d(camada, sec) {
  var mat = camada.material || {};
  sec.append(textura3d(camada, "material.texture"),
    seletor("material.blend", ["alpha", "add"], mat.blend || "alpha", trocar3d(camada, "material.blend")),
    seletor("material.billboard", ["none", "enabled", "fixed_y", "particles"],
      mat.billboard || "none", trocar3d(camada, "material.billboard")),
    seletor("material.cull", ["back", "front", "disabled"], mat.cull || "back", trocar3d(camada, "material.cull")),
    numero3d("material.priority", PRIORIDADE_3D, mat.priority ?? 0, function (v) {
      gravarCampo3d(camada, "material.priority", v);
    }));
}

function emissao3d(camada, sec) {
  var emissao = camada.emission || {};
  sec.append(seletor("emission.shape", ["point", "sphere", "sphere_surface", "box"],
    emissao.shape || "point", trocar3d(camada, "emission.shape")),
    numero3d("emission.radius", POSITIVO_3D, emissao.radius ?? 1, function (v) {
      gravarCampo3d(camada, "emission.radius", v);
    }), ...vetor3d(camada, "emission.extents", [1, 1, 1], POSITIVO_3D));
}

function atalhosDirecao3d(camada) {
  var caixa = elemento("div", "atalhos-dir");
  [["+X", [1, 0, 0]], ["-X", [-1, 0, 0]], ["+Y", [0, 1, 0]], ["-Y", [0, -1, 0]], ["+Z", [0, 0, 1]], ["-Z", [0, 0, -1]]]
    .forEach(function (par) { caixa.append(botaoDo(par[0], function () { gravarCampo3d(camada, "direction", par[1].slice()); })); });
  return campo("direção rápida", caixa);
}

function campos3d(_i, camada, sec) {
  if (camada.type === "particles3d") {
    sec.append(caixa3d(camada, "one_shot"),
      atalhosDirecao3d(camada),
      ...vetor3d(camada, "direction", [1, 0, 0], NUMERO_3D),
      ...vetor3d(camada, "gravity", [0, -9.8, 0], NUMERO_3D));
    emissao3d(camada, sec);
    material3d(camada, sec);
    // O parser de particles3d aceita HDR em color e usa paradas hex em color_ramp.
    sec.append(...vetor3d(camada, "color", [1, 1, 1, 1], NUMERO_3D),
      blocoAparencia3d(camada, "color_ramp", [[0, "#ffffff"], [1, "#ffffff"]]),
      blocoAparencia3d(camada, "alpha_curve", [[0, 1], [1, 1]]));
  } else if (camada.type === "trail3d") {
    sec.append(textura3d(camada, "texture"),
      ...vetor3d(camada, "scroll", [0, 0], NUMERO_3D),
      blocoAparencia3d(camada, "color_ramp", [[0, [1, 1, 1, 1]], [1, [1, 1, 1, 1]]]),
      blocoAparencia3d(camada, "curve", [[0, 1], [1, 1]]),
      caixa3d(camada, "use_red_as_alpha"), caixa3d(camada, "billboard"),
      numero3d("priority", PRIORIDADE_3D, camada.priority ?? 0, function (v) {
        camada.priority = v;
      }));
  }
}
