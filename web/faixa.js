// A edição que cruza os extremos alarga a faixa antes de reduzi-la a um ponto.
function cruzarFaixa(i, camada, extremos, valor) {
  var primeiro = extremos[0], segundo = extremos[1], anterior = primeiro.ler();
  if (!enviarParametro(i, primeiro.caminho, valor)) return;
  if (!enviarParametro(i, segundo.caminho, valor)) {
    var motivo = ultimoErro;
    enviarParametro(i, primeiro.caminho, anterior);
    mostrar(motivo);
    return;
  }
  gravarAjuste(i, camada, function (c) {
    definirCaminho(c, primeiro.caminho, valor);
    definirCaminho(c, segundo.caminho, valor);
  });
}

function lerControlesDaFaixa(pares) {
  pares.forEach(function (par) {
    var v = par.ler();
    if (v < +par.slider.min) par.slider.min = v;
    if (v > +par.slider.max) par.slider.max = v;
    if (par.step && Math.abs(v / par.step - Math.round(v / par.step)) > 1e-6) par.slider.step = "any";
    par.slider.value = par.numero.value = v;
    par.numero.defaultValue = par.numero.value;
  });
}

function editarFaixa(i, camada, pares, edicao) {
  var lado = edicao[0], valor = edicao[1], par = pares[lado], outro = pares[1 - lado];
  if (camadaEditavel(i, camada)) {
    var cruzou = lado === 0 ? valor > outro.ler() : valor < outro.ler();
    if (cruzou) cruzarFaixa(i, camada, [outro, par], valor);
    else ajustar(i, camada, par.caminho, valor);
  }
  lerControlesDaFaixa(pares);
}

// Dois cursores no mesmo trilho e uma entrada numérica por extremo.
function faixa(i, camada, pmin, pmax) {
  var base = pmin.path.split(".")[0], trilho = elemento("div", "trilho"), numeros = elemento("div", "numeros");
  var pares = [pmin, pmax].map(function (spec, lado) {
    var ler = function () { return valorDoCaminho(camada, spec.path, spec.def); };
    var s = entrada("range", spec, ler()), n = entrada("number", spec, ler());
    s.oninput = function () { editarFaixa(i, camada, pares, [lado, +s.value]); };
    n.onchange = function () { editarFaixa(i, camada, pares, [lado, +n.value]); };
    s.dataset.focoCampo = spec.path;
    trilho.append(s);
    var rotulo = campo(spec.path.split(".")[1], n);
    rotulo.dataset.campo = spec.path;
    numeros.append(rotulo);
    return { caminho: spec.path, ler: ler, slider: s, numero: n, step: spec.step };
  });
  lerControlesDaFaixa(pares);
  var raiz = elemento("div", "faixa");
  raiz.append(nomeDoCampo(base, dicaDoCampo(camada.type, base)), trilho, numeros);
  return raiz;
}
