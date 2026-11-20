var GodotGlow = (function () {
  var NIVEIS = [0, 0.8, 0.4, 0.1, 0, 0, 0];
  var FORA = [["glow_strength", 1], ["glow_bloom", 0], ["glow_hdr_luminance_cap", 12]];

  function opt(v, padrao) { return v === undefined ? padrao : v; }

  function confere(p) {
    FORA.forEach(function (par) {
      if (p[par[0]] !== undefined && p[par[0]] !== par[1]) {
        throw new Error("WorldEnvironment: " + par[0] + " " + p[par[0]] + " não é portado (o padrão é " + par[1] + ")");
      }
    });
    if (p.glow_normalized === true) throw new Error("WorldEnvironment: glow_normalized true não é portado");
    if (p.glow_map !== undefined) throw new Error("WorldEnvironment: glow_map não é portado");
  }

  function ambiente(r, subDe) {
    var we = r.nos.find(function (n) { return n.tipo === "WorldEnvironment"; });
    var env = we && subDe(we.props.environment, r);
    if (!env || env.props.glow_enabled !== true) return undefined;
    var p = env.props;
    var modo = opt(p.glow_blend_mode, 1);
    if (modo !== 0) throw new Error("WorldEnvironment: glow_blend_mode " + modo + " não é portado (só 0, aditivo)");
    confere(p);
    return {
      enabled: true,
      threshold: opt(p.glow_hdr_threshold, 1),
      scale: opt(p.glow_hdr_scale, 2),
      intensity: opt(p.glow_intensity, 0.3),
      levels: NIVEIS.map(function (padrao, i) { return opt(p["glow_levels/" + (i + 1)], padrao); }),
      blend: modo
    };
  }

  return { ambiente: ambiente };
})();

if (typeof module !== "undefined") module.exports = GodotGlow;
