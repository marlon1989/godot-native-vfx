// Fase 6G: prefabs compostos de uma raiz ProjectileMove.gd. O muzzle anda com o projétil; o impacto nasce parado no ponto
// de contato, virado para a normal (parede à frente = rotação de 180° em Y). As camadas dos prefabs são anexadas ao fim
// do efeito, com prefixo "Muzzle/" ou "Impact/", e as do projétil acabam no contato (end).
// Funções sem DOM e sem fs: o leitor de res:// e o importador (importarTscn) vêm de fora, como em godot_import.js.
var GodotPrefab = (function () {
  var FPS = 60;
  // shortcut: tempo de voo fixo, sem colisão física; trocar quando houver colisão.
  var VOO = 90;
  var PROFUNDIDADE_MAX = 4;
  var LIMITE_QUADROS = 1e6;
  // Rotação de 180° em Y, por linhas: cos = -1 e sin = 0 exatos (o Basis do Godot com θ = π, sem Math.cos(Math.PI)).
  var RY180 = [-1, 0, 0, 0, 1, 0, 0, 0, -1];
  var PREFABS = ["muzzle_prefab", "impact_prefab"];

  // Número finito, sem -0 e com 12 dígitos: NaN e infinito nunca chegam ao texto (JSON.stringify os grava como null).
  function limpo(x) {
    if (!Number.isFinite(x)) throw new Error("valor não finito no importador: " + x);
    return Number(x.toPrecision(12)) + 0;
  }

  // Transform de 12 floats (base por linhas e origem): P · t, onde P = T(d) · R_y(180°) e t é o transform local.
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

  // Caminho res:// do prefab declarado na raiz; null quando a propriedade não existe ou está vazia no .tscn.
  function caminhoDe(raiz, r, prop) {
    var ref = raiz.props[prop];
    if (ref === undefined || ref === null) return null;
    if (ref.ref !== "ext") throw new Error(prop + ": precisa ser um PackedScene externo (res://)");
    return r.exts[ref.id].path;
  }

  // Texto do prefab: sem leitor, ilegível ou vazio é erro com o caminho e a propriedade (nunca cai no projétil sozinho).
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

  // Pilha de caminhos ativos: ciclo e profundidade acima do limite são erro com a cadeia.
  function checarPilha(res, pilha) {
    var cadeia = pilha.concat([res]);
    if (pilha.indexOf(res) >= 0) throw new Error("prefabs em ciclo: " + cadeia.join(" → "));
    if (cadeia.length > PROFUNDIDADE_MAX) {
      throw new Error("prefabs aninhados demais (limite " + PROFUNDIDADE_MAX + "): " + cadeia.join(" → "));
    }
  }

  // Camadas do prefab, importadas com a pilha do arquivo atual mais este caminho. Sem camadas é erro.
  function camadasDe(prop, res, r, importar) {
    checarPilha(res, r.pilha);
    var id = res.split("/").pop().replace(/\.tscn$/, "");
    var sub = importar(textoDe(res, prop, r.ler), id, r.ler, r.pilha.concat([res]));
    if (!sub.layers.length) throw new Error(prop + " " + res + ": sem camadas");
    return sub.layers;
  }

  function comoMuzzle(c) {
    return Object.assign({}, c, { name: "Muzzle/" + c.name, follow: true });
  }

  // O impacto nasce no contato: start + T, origem transladada pelo voo e virada para a normal; não segue o emissor.
  function comoImpacto(c, P) {
    var out = Object.assign({}, c, { name: "Impact/" + c.name, start: c.start + VOO, follow: false, transform: transformar(P, c.transform) });
    if (c.end !== undefined) out.end = c.end + VOO;
    if (out.start > LIMITE_QUADROS || (out.end !== undefined && out.end > LIMITE_QUADROS)) {
      throw new Error("impacto " + c.name + ": passa de " + LIMITE_QUADROS + " quadros");
    }
    return out;
  }

  // Quadro em que a camada acaba: o end, ou o start + a vida.
  function fimDe(c) { return c.end !== undefined ? c.end : c.start + c.life; }

  function duracao(camadas) {
    return camadas.reduce(function (m, c) { return Math.max(m, fimDe(c)); }, 60);
  }

  // Nomes únicos depois do prefixo: colisão é erro, sem renomear.
  function checarNomes(camadas) {
    var vistos = new Set();
    camadas.forEach(function (c) {
      if (vistos.has(c.name)) throw new Error("camada repetida: " + c.name);
      vistos.add(c.name);
    });
  }

  // Compõe o efeito de um ProjectileMove: o projétil acaba no contato, e os prefabs declarados vão para o fim (muzzle,
  // depois impacto). `importar` é o importarTscn, para ler os prefabs com a mesma regra.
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

  return { componer: componer, camadasDe: camadasDe, transformar: transformar, limpo: limpo, VOO: VOO };
})();

if (typeof module !== "undefined") module.exports = GodotPrefab;
