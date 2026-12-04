var GodotPrefab = (function () {
  var FPS = 60;
  var VOO = 90;
  var PROFUNDIDADE_MAX = 4;
  var LIMITE_QUADROS = 1e6;
  var IDENTIDADE = [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0];
  var RY180 = [-1, 0, 0, 0, 1, 0, 0, 0, -1];
  var PREFABS = ["muzzle_prefab", "impact_prefab"];

  function limpo(x) {
    if (!Number.isFinite(x)) throw new Error("valor não finito no importador: " + x);
    return Number(x.toPrecision(12)) + 0;
  }

  function compor(P, t) {
    var base = [], origem = [];
    for (var i = 0; i < 3; i++) {
      for (var j = 0; j < 3; j++) {
        base.push(P[3 * i] * t[j] + P[3 * i + 1] * t[3 + j] + P[3 * i + 2] * t[6 + j]);
      }
    }
    for (var k = 0; k < 3; k++) {
      origem.push(P[3 * k] * t[9] + P[3 * k + 1] * t[10] + P[3 * k + 2] * t[11] + P[9 + k]);
    }
    return base.concat(origem);
  }

  function transformar(P, t) { return compor(P, t).map(limpo); }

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

  function mundoNo(no, r) {
    if (!no || no.pai === undefined) return IDENTIDADE;
    var local = no.props.transform || IDENTIDADE;
    if (no.pai === ".") return local;
    var pai = r.porCaminho[no.pai];
    return pai ? transformar(mundoNo(pai, r), local) : local;
  }

  function inv3(b) {
    var c00 = b[4] * b[8] - b[5] * b[7];
    var c01 = b[5] * b[6] - b[3] * b[8];
    var c02 = b[3] * b[7] - b[4] * b[6];
    var det = b[0] * c00 + b[1] * c01 + b[2] * c02;
    if (Math.abs(det) < 1e-12) return null;
    return [
      c00 / det, (b[2] * b[7] - b[1] * b[8]) / det, (b[1] * b[5] - b[2] * b[4]) / det,
      c01 / det, (b[0] * b[8] - b[2] * b[6]) / det, (b[2] * b[3] - b[0] * b[5]) / det,
      c02 / det, (b[1] * b[6] - b[0] * b[7]) / det, (b[0] * b[4] - b[1] * b[3]) / det,
    ];
  }

  function mulVec(b, v) {
    return [
      b[0] * v[0] + b[1] * v[1] + b[2] * v[2],
      b[3] * v[0] + b[4] * v[1] + b[5] * v[2],
      b[6] * v[0] + b[7] * v[1] + b[8] * v[2],
    ];
  }

  function ehColisorEstatico(no, r) {
    if (no.tipo !== "CollisionShape3D" || no.props.disabled === true) return false;
    var pai = no.pai;
    while (pai !== undefined && pai !== ".") {
      var p = r.porCaminho[pai];
      if (!p) return false;
      if (p.tipo === "StaticBody3D") return true;
      pai = p.pai;
    }
    return false;
  }

  function tempoNaCaixa(vel, m, meio) {
    var inv = inv3(m);
    if (!inv) return null;
    var o = mulVec(inv, [-m[9], -m[10], -m[11]]), d = mulVec(inv, vel);
    var tmin = -Infinity, tmax = Infinity;
    for (var i = 0; i < 3; i++) {
      if (Math.abs(d[i]) < 1e-12) {
        if (o[i] < -meio[i] || o[i] > meio[i]) return null;
      } else {
        var t1 = (-meio[i] - o[i]) / d[i], t2 = (meio[i] - o[i]) / d[i];
        tmin = Math.max(tmin, Math.min(t1, t2));
        tmax = Math.min(tmax, Math.max(t1, t2));
      }
    }
    return tmax >= Math.max(tmin, 0) && tmin > 0 ? tmin : null;
  }

  function quadrosDeVoo(vel, r) {
    var menor = Infinity;
    r.nos.forEach(function (no) {
      if (!ehColisorEstatico(no, r)) return;
      var ref = no.props.shape;
      var forma = ref && ref.ref === "sub" ? r.subs[ref.id] : null;
      if (!forma || forma.tipo !== "BoxShape3D") return;
      var tam = forma.props.size || [1, 1, 1];
      var t = tempoNaCaixa(vel, mundoNo(no, r), [tam[0] / 2, tam[1] / 2, tam[2] / 2]);
      if (t !== null && t < menor) menor = t;
    });
    if (!Number.isFinite(menor)) return VOO;
    var q = Math.max(1, Math.round(menor * FPS));
    if (q > LIMITE_QUADROS) throw new Error("voo: passa de " + LIMITE_QUADROS + " quadros");
    return q;
  }

  function comoImpacto(c, P, voo) {
    var out = Object.assign({}, c, { name: "Impact/" + c.name, start: c.start + voo, follow: false, transform: transformar(P, c.transform) });
    if (c.end !== undefined) out.end = c.end + voo;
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
    var voo = quadrosDeVoo(e.motion.velocity, r);
    var P = RY180.concat(e.motion.velocity.map(function (v) { return limpo(v * voo / FPS); }));
    e.layers.forEach(function (c) {
      if (c.start >= voo) throw new Error("camada " + c.name + " começa depois do voo (" + voo + " quadros)");
      c.end = voo;
    });
    var muzzle = caminhoDe(raiz, r, PREFABS[0]), impacto = caminhoDe(raiz, r, PREFABS[1]);
    var extras = muzzle ? camadasDe(PREFABS[0], muzzle, r, importar).map(comoMuzzle) : [];
    if (impacto) {
      extras = extras.concat(camadasDe(PREFABS[1], impacto, r, importar).map(function (c) { return comoImpacto(c, P, voo); }));
    }
    e.layers = e.layers.concat(extras);
    checarNomes(e.layers);
    e.duration = duracao(e.layers);
  }

  return { componer: componer, importarSub: importarSub, camadasDe: camadasDe, transformar: transformar, compor: compor, limpo: limpo, VOO: VOO };
})();

if (typeof module !== "undefined") module.exports = GodotPrefab;
