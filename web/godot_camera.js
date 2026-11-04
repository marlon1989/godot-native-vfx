// Fase 6H-H1: a câmera da cena (Camera3D do .tscn) como {position, target, fov} do efeito, a câmera de vfx_3d.c.
// Funções puras, como godot_prefab.js: o transform do mundo vem de fora (mundo(no, r), em godot_import.js).
var GodotCamera = (function () {
  // O alvo fica 15 unidades na frente: a imagem depende só de posição e direção, então a distância é escolha livre.
  var DISTANCIA = 15;
  var FOV_PADRAO = 75; // padrão do Godot quando a câmera não grava fov
  var TOL_ROLAGEM = 1e-4;

  // Número com 12 dígitos e sem -0 (como o importador escreve os transforms).
  function limpo(x) { return Number(x.toPrecision(12)) + 0; }

  // A câmera que vale: a última com current = true (cada uma toma a vez ao entrar na árvore); sem nenhuma, a primeira.
  function escolhida(r) {
    var cams = r.nos.filter(function (n) { return n.tipo === "Camera3D"; });
    var atuais = cams.filter(function (n) { return n.props.current === true; });
    return atuais.length ? atuais[atuais.length - 1] : cams[0];
  }

  // Projeção e aspecto fora do padrão não são portados: erro com o nome da câmera, nunca câmera torta em silêncio.
  function confere(no) {
    var p = no.props;
    if (p.projection !== undefined && p.projection !== 0) {
      throw new Error("Camera3D " + no.nome + ": projection " + p.projection + " não é portada (só perspectiva)");
    }
    if (p.keep_aspect !== undefined && p.keep_aspect !== 1) {
      throw new Error("Camera3D " + no.nome + ": keep_aspect " + p.keep_aspect + " não é portado (o fov viria horizontal)");
    }
  }

  // Posição = origem do mundo; a frente é −(coluna 2 da base), como a Camera3D do Godot (que olha para −Z).
  function daCena(r, mundo) {
    var no = escolhida(r), t, f, n, pos, alvo;
    if (!no) return undefined;
    confere(no);
    t = mundo(no, r);
    if (Math.abs(t.b[3]) > TOL_ROLAGEM) throw new Error("Camera3D " + no.nome + ": rolagem (eixo x inclinado) não é portada");
    pos = t.o.map(limpo);
    f = [-t.b[2], -t.b[5], -t.b[8]];
    n = Math.sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    alvo = pos.map(function (p, i) { return limpo(p + f[i] / n * DISTANCIA); });
    return { position: pos, target: alvo, fov: no.props.fov === undefined ? FOV_PADRAO : no.props.fov };
  }

  return { daCena: daCena };
})();

if (typeof module !== "undefined") module.exports = GodotCamera;
