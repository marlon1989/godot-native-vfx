var GodotCamera = (function () {
  var DISTANCIA = 15;
  var FOV_PADRAO = 75;
  var TOL_ROLAGEM = 1e-4;

  function limpo(x) { return Number(x.toPrecision(12)) + 0; }

  function escolhida(r) {
    var cams = r.nos.filter(function (n) { return n.tipo === "Camera3D"; });
    var atuais = cams.filter(function (n) { return n.props.current === true; });
    return atuais.length ? atuais[atuais.length - 1] : cams[0];
  }

  function confere(no) {
    var p = no.props;
    if (p.projection !== undefined && p.projection !== 0) {
      throw new Error("Camera3D " + no.nome + ": projection " + p.projection + " não é portada (só perspectiva)");
    }
    if (p.keep_aspect !== undefined && p.keep_aspect !== 1) {
      throw new Error("Camera3D " + no.nome + ": keep_aspect " + p.keep_aspect + " não é portado (o fov viria horizontal)");
    }
  }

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
