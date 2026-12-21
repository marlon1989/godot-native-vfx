var GodotImport = (function () {
  var tscn = typeof module !== "undefined" ? require("./godot_tscn.js") : GodotTscn;
  var prefab = typeof module !== "undefined" ? require("./godot_prefab.js") : GodotPrefab;
  var camera = typeof module !== "undefined" ? require("./godot_camera.js") : GodotCamera;
  var glowMod = typeof module !== "undefined" ? require("./godot_glow.js") : GodotGlow;
  var shaderMod = typeof module !== "undefined" ? require("./godot_shader.js") : GodotShader;
  var FPS = 60;
  var BLEND = ["mix", "add", "sub", "mul"];
  var BILLBOARD = ["none", "enabled", "fixed_y", "particles"];
  var CULL = ["back", "front", "disabled"];
  var COR_PADRAO = [0, 0, 0, 1, 1, 1, 1, 1];
  var IDENTIDADE = [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0];

  function opt(v, padrao) { return v === undefined ? padrao : v; }
  function quadros(segundos) { return Math.round(segundos * FPS); }
  function arred3(x) { return Math.round(x * 1000) / 1000 + 0; }

  function subDe(ref, r) { return ref && ref.ref === "sub" ? r.subs[ref.id] : null; }
  function propsDe(ref, r) { var s = subDe(ref, r); return s ? s.props : {}; }

  function indexarImports(textos) {
    var mapa = {};
    (textos || []).forEach(function (t) {
      var s = /source_file="([^"]+)"/.exec(t);
      if (!s) return;
      var re = /"(res:\/\/\.godot\/imported\/[^"]+)"/g, m;
      while ((m = re.exec(t))) mapa[m[1]] = s[1];
    });
    return mapa;
  }

  function caminho(res, r) {
    if (res.startsWith("res://presets/")) return res.slice(6);
    var mapa = r && r.ler ? r.ler.importados : null;
    if (mapa) {
      if (mapa[res]) return "demo/" + mapa[res].replace("res://", "");
      if (/^res:\/\/\.godot\/imported\//.test(res)) throw new Error("recurso importado sem .import correspondente: " + res);
    }
    var m = /imported\/(.+?)-[0-9a-f]{32}\./.exec(res);
    return m ? "demo/Textures/" + m[1] : "demo/" + res.replace("res://", "");
  }

  function pontos(props) {
    var d = props._data, out = [];
    for (var i = 0; i < d.length; i += 5) out.push({ x: d[i][0], y: d[i][1], esq: d[i + 1], dir: d[i + 2] });
    return out;
  }

  function bezier(a, b, u) {
    var d = b.x - a.x, p1 = a.y + a.dir * d / 3, p2 = b.y - b.esq * d / 3, v = 1 - u;
    return v * v * v * a.y + 3 * v * v * u * p1 + 3 * v * u * u * p2 + u * u * u * b.y;
  }

  function avaliar(ps, x) {
    if (x <= ps[0].x) return ps[0].y;
    for (var i = 1; i < ps.length; i++) {
      if (x <= ps[i].x) return bezier(ps[i - 1], ps[i], (x - ps[i - 1].x) / (ps[i].x - ps[i - 1].x));
    }
    return ps[ps.length - 1].y;
  }

  function amostrar(props) {
    var ps = pontos(props), out = [];
    for (var k = 0; k < 16; k++) out.push([arred3(k / 15), arred3(avaliar(ps, k / 15))]);
    return out;
  }

  function curvaDaTextura(ref, r) {
    var t = subDe(ref, r);
    return t ? amostrar(propsDe(t.props.curve, r)) : null;
  }

  function refinarEscala(ps, ts) {
    var erro = -1, indice = -1, proximo;
    for (var i = 1; i < ts.length; i++) {
      var a = ts[i - 1], b = ts[i], ya = avaliar(ps, a), yb = avaliar(ps, b);
      for (var j = 1; j <= 3; j++) {
        var x = arred3(a + (b - a) * j / 4);
        if (x <= a || x >= b) continue;
        var dif = Math.abs(avaliar(ps, x) - (ya + (yb - ya) * (x - a) / (b - a)));
        if (dif > erro) {
          erro = dif;
          indice = i;
          proximo = x;
        }
      }
    }
    if (indice < 0) return false;
    ts.splice(indice, 0, proximo);
    return true;
  }

  function amostrarEscala(props) {
    var ps = pontos(props);
    var ts = Array.from(new Set([0].concat(ps.map(function (p) { return arred3(p.x); }), [1])))
      .filter(function (t) { return t >= 0 && t <= 1; }).sort(function (a, b) { return a - b; });
    if (ts.length > 16) return amostrar(props);
    while (ts.length < 16 && refinarEscala(ps, ts)) {}
    return ts.map(function (t) { return [t, arred3(avaliar(ps, t))]; });
  }

  function hex(c) {
    return "#" + c.slice(0, 4).map(function (v) {
      var n = Math.round(Math.min(Math.max(v, 0), 1) * 255);
      return (n < 16 ? "0" : "") + n.toString(16);
    }).join("");
  }

  function gradiente(props, hdr) {
    var cores = props.colors || COR_PADRAO, n = cores.length / 4, out = [];
    for (var i = 0; i < n; i++) {
      var t = props.offsets ? props.offsets[i] : (n > 1 ? i / (n - 1) : 0);
      var rgba = cores.slice(4 * i, 4 * i + 4);
      out.push(hdr ? [t, rgba] : [arred3(t), hex(rgba)]);
    }
    return out;
  }

  function gradienteDaTextura(ref, r, allowHdr) {
    var t = subDe(ref, r);
    return t ? gradiente(propsDe(t.props.gradient, r), allowHdr && t.props.use_hdr === true) : null;
  }

  function gradiente2D(p, r) {
    return {
      gradient: gradiente(propsDe(p.gradient, r)),
      from: opt(p.fill_from, [0, 0]),
      to: opt(p.fill_to, [1, 0]),
      repeat: opt(p.repeat, 0),
    };
  }

  function recurso(ref, r) {
    if (ref.ref === "ext") return caminho(r.exts[ref.id].path, r);
    var s = r.subs[ref.id];
    switch (s.tipo) {
      case "CompressedTexture2D": return caminho(s.props.load_path, r);
      case "GradientTexture2D": return gradiente2D(s.props, r);
      case "GradientTexture1D": return gradienteDaTextura(ref, r);
      case "CurveTexture": return curvaDaTextura(ref, r);
      case "Gradient": return gradiente(s.props);
      case "Curve": return amostrar(s.props);
      default: return null;
    }
  }

  function valorDe(v, r) {
    if (v === null || typeof v !== "object") return v;
    if (Array.isArray(v)) return v.map(function (x) { return valorDe(x, r); });
    if (v.ref) return recurso(v, r);
    return v;
  }

  function material(ref, r) {
    var s = subDe(ref, r) || { tipo: "StandardMaterial3D", props: {} }, p = s.props;
    if (s.tipo === "ShaderMaterial") return shaderMod.materialDeShader(p, r, valorDe, opt(p.render_priority, 0));
    var m = {
      blend: BLEND[opt(p.blend_mode, 0)],
      billboard: BILLBOARD[opt(p.billboard_mode, 0)],
      cull: CULL[opt(p.cull_mode, 0)],
      priority: opt(p.render_priority, 0),
    };
    if (p.albedo_texture) m.texture = valorDe(p.albedo_texture, r);
    if (p.vertex_color_is_srgb === true) m.vertex_srgb = true;
    return m;
  }

  function desenho(ref, r) {
    if (!ref) return null;
    if (ref.ref === "ext") return { mesh: caminho(r.exts[ref.id].path, r) };
    var s = subDe(ref, r);
    return s && s.tipo === "QuadMesh" ? { mesh: "quad", size: opt(s.props.size, [1, 1]) } : null;
  }

  function faixa(pm, nome, padrao) {
    var d = opt(padrao, 0);
    return { min: opt(pm[nome + "_min"], d), max: opt(pm[nome + "_max"], d) };
  }

  function escala(pm, r) {
    var e = faixa(pm, "scale", 1), t = subDe(pm.scale_curve, r);
    if (t && t.tipo === "CurveXYZTexture") {
      e.curve_xyz = ["curve_x", "curve_y", "curve_z"].map(function (k) { return amostrar(propsDe(t.props[k], r)); });
    } else if (t) {
      e.curve = amostrarEscala(propsDe(t.props.curve, r));
    }
    return e;
  }

  function emissao(pm) {
    var f = opt(pm.emission_shape, 0), raio = opt(pm.emission_sphere_radius, 1), esc = pm.emission_shape_scale;
    var out = f === 1 ? { shape: "sphere", radius: raio }
      : f === 2 ? { shape: "sphere_surface", radius: raio }
      : f === 3 ? { shape: "box", extents: opt(pm.emission_box_extents, [1, 1, 1]) }
      : { shape: "point" };
    if (esc) out.scale = esc;
    return out;
  }

  function turbulencia(pm) {
    if (pm.turbulence_enabled !== true) return null;
    if (opt(pm.turbulence_initial_displacement_min, 0) !== 0 || opt(pm.turbulence_initial_displacement_max, 0) !== 0) {
      throw new Error("turbulence_initial_displacement não suportado");
    }
    return {
      strength: opt(pm.turbulence_noise_strength, 1),
      scale: opt(pm.turbulence_noise_scale, 9),
      speed: opt(pm.turbulence_noise_speed, [0, 0, 0]),
      speed_random: opt(pm.turbulence_noise_speed_random, 0.2),
      influence: { min: opt(pm.turbulence_influence_min, 0.1), max: opt(pm.turbulence_influence_max, 0.1) },
    };
  }

  function colisao(pm) {
    if (opt(pm.collision_mode, 0) < 1) return null;
    return { bounce: opt(pm.collision_bounce, 0), friction: opt(pm.collision_friction, 0) };
  }

  function faixaComCurva(pm, nome, r) {
    var f = faixa(pm, nome), c = curvaDaTextura(pm[nome + "_curve"], r);
    if (c) f.curve = c;
    return f;
  }

  function movimento(pm, r, hasPm) {
    var o = {
      emission: emissao(pm),
      direction: opt(pm.direction, [1, 0, 0]),
      spread: opt(pm.spread, 45),
      gravity: opt(pm.gravity, hasPm ? [0, -9.8, 0] : [0, 0, 0]),
      speed: faixa(pm, "initial_velocity"),
      radial_accel: faixaComCurva(pm, "radial_accel", r),
      damping: faixaComCurva(pm, "damping", r),
      angle: faixa(pm, "angle"),
      scale: escala(pm, r),
      color: opt(pm.color, [1, 1, 1, 1]),
      align_y: pm.particle_flag_align_y === true,
      turbulence: turbulencia(pm),
      collision: colisao(pm),
    };
    if (pm.color_ramp) o.color_ramp = gradienteDaTextura(pm.color_ramp, r);
    if (pm.alpha_curve) o.alpha_curve = curvaDaTextura(pm.alpha_curve, r);
    return o;
  }

  function camadaParticulas(no, r, inicio) {
    var p = no.props, pm = propsDe(p.process_material, r);
    var c = {
      type: "particles3d",
      name: no.nome,
      start: inicio,
      transform: transformacao(no, r),
      amount: opt(p.amount, 8),
      life: quadros(opt(p.lifetime, 1)),
      life_random: opt(pm.lifetime_randomness, 0),
      one_shot: p.one_shot === true,
      explosiveness: opt(p.explosiveness, 0),
      randomness: opt(p.randomness, 0),
      local_coords: p.local_coords === true,
      draw: desenho(p.draw_pass_1, r),
      material: material(p.material_override, r),
    };
    if (p.preprocess) c.prewarm = quadros(p.preprocess);
    return Object.assign(c, movimento(pm, r, Boolean(p.process_material)));
  }

  function ehTrilha(no, r) {
    var sc = no.props.script;
    return !!sc && sc.ref === "ext" && /GPUTrail3D\.gd$/.test(r.exts[sc.id].path);
  }

  function trilhaExportada(no, r, inicio) {
    var p = no.props, malha = subDe(p.draw_pass_1, r), mat = propsDe(p.material_override, r);
    if (!p.trail_enabled || !malha || malha.tipo !== "RibbonTrailMesh") {
      throw new Error("trilha " + no.nome + ": RibbonTrailMesh ausente ou desativada");
    }
    var c = {
      type: "trail3d", name: no.nome, start: inicio, transform: transformacao(no, r),
      priority: opt(mat.render_priority, 0), life: quadros(p.lifetime),
      length: malha.props.sections, length_seconds: p.trail_lifetime,
      billboard: p.transform_align === 3,
      scroll: opt(mat["shader_parameter/Scroll"], [0, 0]),
      use_red_as_alpha: mat["shader_parameter/UseRedAsAlpha"] === true,
    };
    var tex = mat["shader_parameter/MainTex"], ramp = mat["shader_parameter/ColorRamp"];
    if (tex) c.texture = valorDe(tex, r);
    if (ramp) c.color_ramp = gradienteDaTextura(ramp, r, true);
    if (malha.props.curve) c.curve = amostrarEscala(propsDe(malha.props.curve, r));
    return c;
  }

  function camadaTrilha(no, r, inicio) {
    var p = no.props, comprimento = opt(p.length, 100);
    var mat = p.material_override || propsDe(p.draw_pass_1, r).material;
    var c = {
      type: "trail3d",
      name: no.nome,
      start: inicio,
      priority: opt(propsDe(mat, r).render_priority, 0),
      transform: transformacao(no, r),
      life: quadros(opt(p.lifetime, 1)),
      length: comprimento,
      length_seconds: arred3(opt(p.length_seconds, comprimento / FPS)),
      texture: p.texture ? valorDe(p.texture, r) : null,
      scroll: opt(p.scroll, [0, 0]),
      use_red_as_alpha: p.use_red_as_alpha === true,
      billboard: p.billboard === true,
    };
    if (p.color_ramp) c.color_ramp = gradienteDaTextura(p.color_ramp, r, true);
    if (p.curve) c.curve = curvaDaTextura(p.curve, r);
    return c;
  }

  function mundo(no, r) {
    if (no.pai === undefined) return IDENTIDADE;
    var local = no.props.transform ? no.props.transform.slice(0, 12) : IDENTIDADE;
    if (no.pai === ".") return local;
    var pai = r.porCaminho[no.pai];
    return pai ? prefab.compor(mundo(pai, r), local) : local;
  }

  function limpar(x) { return Number(x.toPrecision(12)); }

  function transformacao(no, r) {
    return mundo(no, r).map(limpar);
  }

  function mundoDaCamera(no, r) {
    var t = mundo(no, r);
    return { b: t.slice(0, 9), o: t.slice(9, 12) };
  }

  function chao(caixa, r) {
    var w = mundo(caixa, r), tam = opt(caixa.props.size, [2, 2, 2]);
    return limpar(w[10] + w[4] * tam[1] / 2);
  }

  function velocidadeDaRaiz(raiz, r) {
    var sc = raiz && raiz.props.script;
    if (!sc || sc.ref !== "ext" || !/ProjectileMove\.gd$/.test(r.exts[sc.id].path)) return null;
    var speed = opt(raiz.props.speed, 10);
    if (!Number.isFinite(speed) || speed === 0) throw new Error("ProjectileMove: speed " + speed + " inválido (finito e diferente de 0)");
    return [0, 0, 0 - speed];
  }

  function atrasoDosRastros(raiz, r, nome) {
    var sc = raiz && raiz.props.script;
    if (!sc || sc.ref !== "ext" || !/ProjectileMove\.gd$/.test(r.exts[sc.id].path)) return 0;
    var lista = raiz.props.trails || [];
    return lista.indexOf(nome) >= 0 ? quadros(opt(raiz.props.delay_trails_start, 0.1)) : 0;
  }

  function transformDaInstancia(no, r, texto) {
    if (no.props.transform) return transformacao(no, r);
    var raiz = tscn.indexar(texto).nos.find(function (n) { return n.pai === undefined; });
    if (!raiz || !raiz.props.transform) return transformacao(no, r);
    return transformacao({ pai: no.pai, props: { transform: raiz.props.transform } }, r);
  }

  function camadasDaInstancia(no, r) {
    var sub = prefab.importarSub(no.nome, r.exts[no.instancia.id].path, r, importarTscn);
    var P = transformDaInstancia(no, r, sub.texto);
    return sub.layers.map(function (c) {
      return Object.assign({}, c, { name: no.nome + "/" + c.name, transform: prefab.transformar(P, c.transform) });
    });
  }

  function ehInstancia(no, r) {
    var ref = no.instancia;
    return !!ref && ref.ref === "ext" && /\.tscn$/.test(r.exts[ref.id].path) && no.props.visible !== false;
  }

  function caminhoNo(no) {
    return no.pai && no.pai !== "." ? no.pai + "/" + no.nome : no.nome;
  }

  function qualificarDuplicados(camadas, caminhos) {
    var contagem = {};
    camadas.forEach(function (c) { contagem[c.name] = (contagem[c.name] || 0) + 1; });
    camadas.forEach(function (c, i) {
      if (contagem[c.name] > 1 && caminhos[i]) c.name = caminhos[i];
    });
  }

  function coletarCamadas(r, raiz) {
    var atrasos = (raiz && raiz.props.delays) || {}, camadas = [], caminhos = [];
    r.nos.forEach(function (no) {
      if (no.pai === undefined) return;
      var inicio = quadros(atrasos[no.nome] || 0);
      if (ehTrilha(no, r)) {
        camadas.push(camadaTrilha(no, r, inicio + atrasoDosRastros(raiz, r, no.nome)));
        caminhos.push(caminhoNo(no));
      } else if (no.tipo === "GPUParticles3D") {
        var lerCamada = no.props["metadata/vfx_trail"] === 1 ? trilhaExportada : camadaParticulas;
        camadas.push(lerCamada(no, r, inicio));
        caminhos.push(caminhoNo(no));
      } else if (ehInstancia(no, r)) {
        var subs = camadasDaInstancia(no, r);
        camadas = camadas.concat(subs);
        subs.forEach(function () { caminhos.push(null); });
      }
    });
    if (r.pilha.length === 0) qualificarDuplicados(camadas, caminhos);
    return camadas;
  }

  function restaurarExportacao(e, raiz, r) {
    var p = raiz.props, duracao = p["metadata/vfx_duration"], seed = p["metadata/vfx_seed"];
    if (!Number.isSafeInteger(duracao) || duracao < 1) return;
    e.duration = duracao;
    if (Number.isInteger(seed) && seed >= 0 && seed <= 4294967295) e.seed = seed;
    var vel = p.velocity;
    if (r.porCaminho.Mover && Array.isArray(vel) && vel.length === 3 && vel.every(Number.isFinite)) {
      e.motion = { velocity: vel };
    }
    e.layers.forEach(function (c) {
      if (e.motion) c.follow = !!r.porCaminho["Mover/" + c.name];
      if (p.ends && Number.isFinite(p.ends[c.name])) c.end = quadros(p.ends[c.name]);
    });
  }

  function importarTscn(texto, id, ler, pilha) {
    var r = tscn.indexar(texto);
    r.ler = ler;
    r.pilha = pilha || [];
    var raiz = r.nos.find(function (n) { return n.pai === undefined; });
    var camadas = coletarCamadas(r, raiz);
    var fim = camadas.reduce(function (m, c) { return Math.max(m, c.start + c.life); }, 60);
    var e = { id: id, duration: fim, seed: 1, color_space: "linear", layers: camadas };
    var caixa = r.nos.find(function (n) { return n.tipo === "GPUParticlesCollisionBox3D"; });
    if (caixa) e.floor = chao(caixa, r);
    var vel = velocidadeDaRaiz(raiz, r);
    if (vel) {
      e.motion = { velocity: vel };
      prefab.componer(e, raiz, r, importarTscn);
    } else if (raiz) restaurarExportacao(e, raiz, r);
    var glow = glowMod.ambiente(r, subDe);
    if (glow) e.glow = glow;
    var cam = camera.daCena(r, mundoDaCamera);
    if (cam) e.camera = cam;
    return e;
  }

  return { importarTscn: importarTscn, indexarImports: indexarImports, classificarShader: shaderMod.classificarShader };
})();

if (typeof module !== "undefined") module.exports = GodotImport;
