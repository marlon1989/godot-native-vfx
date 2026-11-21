var GodotPrefab = (function () {
  var FPS = 60;
  var VOO = 90;
  var PROFUNDIDADE_MAX = 4;
  var LIMITE_QUADROS = 1e6;
  var RY180 = [-1, 0, 0, 0, 1, 0, 0, 0, -1];
  var PREFABS = ["muzzle_prefab", "impact_prefab"];

  function limpo(x) {
    if (!Number.isFinite(x)) throw new Error("valor não finito no importador: " + x);
    return Number(x.toPrecision(12)) + 0;
  }

  function transformar(P, t) {
    var base = [], origem = [];
    for (var i = 0; i < 3; i++) {
      for (var j = 0; j < 3; j++) {
        base.push(limpo(P[3 * i] * t[j] + P[3 * i + 1] * t[3 + j] + P[3 * i + 2] * t[6 + j]));
      }
    }
    for (var k = 0; k < 3; k++) {
      origem.push(limpo(P[3 * k] * t[9] + P[3 * k + 1] * t[10] + P[3 * k + 2] * t[11] + P[9 + k]));
    }
    return base.concat(origem);
  }

  function caminhoDe(raiz, r, prop) {
    var ref = raiz.props[prop];
    if (ref === undefined || ref === null) return null;
    if (ref.ref !== "ext") throw new Error(prop + ": precisa ser um PackedScene externo (res://)");
    return r.exts[ref.id].path;
  }

  function textoDe(res, prop, ler) {
    var texto;
    if (!ler) throw new Error(prop + " " + res + ": sem leitor de recursos (ler)");
    try {
      texto = ler(res);
    } catch (e) {
      throw new Error(prop + " " + res + ": ilegível (" + e.message + ")");
    }
    if (!texto) throw new Error(prop + " " + res + ": ausente ou vazio");
    return texto;
  }

  function checarPilha(res, pilha) {
    var cadeia = pilha.concat([res]);
    if (pilha.indexOf(res) >= 0) throw new Error("prefabs em ciclo: " + cadeia.join(" → "));
    if (cadeia.length > PROFUNDIDADE_MAX) {
      throw new Error("prefabs aninhados demais (limite " + PROFUNDIDADE_MAX + "): " + cadeia.join(" → "));
    }
  }

  function importarSub(prop, res, r, importar) {
    checarPilha(res, r.pilha);
    var texto = textoDe(res, prop, r.ler);
    var id = res.split("/").pop().replace(/\.tscn$/, "");
    var sub = importar(texto, id, r.ler, r.pilha.concat([res]));
    if (!sub.layers.length) throw new Error(prop + " " + res + ": sem camadas");
    return { layers: sub.layers, texto: texto };
  }

  function camadasDe(prop, res, r, importar) {
    return importarSub(prop, res, r, importar).layers;
  }

  function comoMuzzle(c) {
    return Object.assign({}, c, { name: "Muzzle/" + c.name, follow: true });
  }

  function comoImpacto(c, P) {
    var out = Object.assign({}, c, { name: "Impact/" + c.name, start: c.start + VOO, follow: false, transform: transformar(P, c.transform) });
    if (c.end !== undefined) out.end = c.end + VOO;
    if (out.start > LIMITE_QUADROS || (out.end !== undefined && out.end > LIMITE_QUADROS)) {
      throw new Error("impacto " + c.name + ": passa de " + LIMITE_QUADROS + " quadros");
    }
    return out;
  }

  function fimDe(c) { return c.end !== undefined ? c.end : c.start + c.life; }

  function duracao(camadas) {
    return camadas.reduce(function (m, c) { return Math.max(m, fimDe(c)); }, 60);
  }

  function checarNomes(camadas) {
    var vistos = new Set();
    camadas.forEach(function (c) {
      if (vistos.has(c.name)) throw new Error("camada repetida: " + c.name);
      vistos.add(c.name);
    });
  }

  function componer(e, raiz, r, importar) {
    var P = RY180.concat(e.motion.velocity.map(function (v) { return limpo(v * VOO / FPS); }));
    e.layers.forEach(function (c) {
      if (c.start >= VOO) throw new Error("camada " + c.name + " começa depois do voo (" + VOO + " quadros)");
      c.end = VOO;
    });
    var muzzle = caminhoDe(raiz, r, PREFABS[0]), impacto = caminhoDe(raiz, r, PREFABS[1]);
    var extras = muzzle ? camadasDe(PREFABS[0], muzzle, r, importar).map(comoMuzzle) : [];
    if (impacto) {
      extras = extras.concat(camadasDe(PREFABS[1], impacto, r, importar).map(function (c) { return comoImpacto(c, P); }));
    }
    e.layers = e.layers.concat(extras);
    checarNomes(e.layers);
    e.duration = duracao(e.layers);
  }

  return { componer: componer, importarSub: importarSub, camadasDe: camadasDe, transformar: transformar, limpo: limpo, VOO: VOO };
})();

if (typeof module !== "undefined") module.exports = GodotPrefab;
