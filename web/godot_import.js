// Fase 6A/6D: importa o texto de um .tscn do Godot 4.4 e devolve o objeto do efeito (JSON do VFX).
// Funções puras: sem DOM e sem fs (o leitor de res:// vem de fora). O parser de texto está em godot_tscn.js.
// Regras e defaults: PLANO_VFX.md, "Fase 6: formato 3D".
var GodotImport = (function () {
  var tscn = typeof module !== "undefined" ? require("./godot_tscn.js") : GodotTscn;
  var prefab = typeof module !== "undefined" ? require("./godot_prefab.js") : GodotPrefab;
  var camera = typeof module !== "undefined" ? require("./godot_camera.js") : GodotCamera;
  var glowMod = typeof module !== "undefined" ? require("./godot_glow.js") : GodotGlow;
  var FPS = 60;
  var BLEND = ["mix", "add", "sub", "mul"];
  var BILLBOARD = ["none", "enabled", "fixed_y", "particles"];
  var CULL = ["back", "front", "disabled"];
  var COR_PADRAO = [0, 0, 0, 1, 1, 1, 1, 1]; // gradiente padrão do Godot: preto opaco -> branco opaco
  var IDENTIDADE = { b: [1, 0, 0, 0, 1, 0, 0, 0, 1], o: [0, 0, 0] };
  // Shaders portados (shaders/godot_*.fs) e os uniforms declarados no código de cada VisualShader que eles cobrem.
  var PORTADOS = {
    godot_scroll: ["MainTex", "Mask", "Speed"],
    godot_dissolve: ["DissolveAmount", "DissolveSpeed", "DissolveTex", "DissolveTiling", "MainTex"],
  };

  function opt(v, padrao) { return v === undefined ? padrao : v; }
  function quadros(segundos) { return Math.round(segundos * FPS); }
  function arred3(x) { return Math.round(x * 1000) / 1000 + 0; }

  function subDe(ref, r) { return ref && ref.ref === "sub" ? r.subs[ref.id] : null; }
  function propsDe(ref, r) { var s = subDe(ref, r); return s ? s.props : {}; }

  // res://Textures/X.png -> demo/Textures/X.png; textura importada (.godot/imported/X.png-<hash>.ctex)
  // -> demo/Textures/X.png.
  // shortcut: o .godot não guarda a pasta de origem; no demo todas as texturas importadas estão em Textures/.
  function caminho(res) {
    var m = /imported\/(.+?)-[0-9a-f]{32}\./.exec(res);
    return m ? "demo/Textures/" + m[1] : "demo/" + res.replace("res://", "");
  }

  function nomeDoArquivo(res) { return res.split("/").pop().replace(/\.[^.]+$/, ""); }

  // Curve::interpolate: _data é uma lista de [posição, tang. esq., tang. dir., modo esq., modo dir.].
  function pontos(props) {
    var d = props._data, out = [];
    for (var i = 0; i < d.length; i += 5) out.push({ x: d[i][0], y: d[i][1], esq: d[i + 1], dir: d[i + 2] });
    return out;
  }

  function bezier(a, b, u) {
    var d = b.x - a.x, p1 = a.y + a.dir * d / 3, p2 = b.y - b.esq * d / 3, v = 1 - u;
    return v * v * v * a.y + 3 * v * v * u * p1 + 3 * v * u * u * p2 + u * u * u * b.y;
  }

  // Antes do primeiro ponto e depois do último vale o y da ponta.
  function avaliar(ps, x) {
    if (x <= ps[0].x) return ps[0].y;
    for (var i = 1; i < ps.length; i++) {
      if (x <= ps[i].x) return bezier(ps[i - 1], ps[i], (x - ps[i - 1].x) / (ps[i].x - ps[i - 1].x));
    }
    return ps[ps.length - 1].y;
  }

  // 16 amostras em t = k/15, arredondadas a 3 casas.
  function amostrar(props) {
    var ps = pontos(props), out = [];
    for (var k = 0; k < 16; k++) out.push([arred3(k / 15), arred3(avaliar(ps, k / 15))]);
    return out;
  }

  function curvaDaTextura(ref, r) {
    var t = subDe(ref, r);
    return t ? amostrar(propsDe(t.props.curve, r)) : null;
  }

  // Escala: preserva os nós da curva e usa as paradas restantes onde a aproximação linear mais se afasta da Bézier.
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
    while (ts.length < 16 && refinarEscala(ps, ts)) { /* insere uma parada */ }
    return ts.map(function (t) { return [t, arred3(avaliar(ps, t))]; });
  }

  // ---------- Gradientes ----------

  function hex(c) {
    return "#" + c.slice(0, 4).map(function (v) {
      var n = Math.round(Math.min(Math.max(v, 0), 1) * 255);
      return (n < 16 ? "0" : "") + n.toString(16);
    }).join("");
  }

  // Gradient: colors são 4 floats por cor; sem offsets, as paradas se espalham de 0 a 1.
  function gradiente(props, hdr) {
    var cores = props.colors || COR_PADRAO, n = cores.length / 4, out = [];
    for (var i = 0; i < n; i++) {
      var t = props.offsets ? props.offsets[i] : (n > 1 ? i / (n - 1) : 0);
      var rgba = cores.slice(4 * i, 4 * i + 4);
      out.push(hdr ? [t, rgba] : [arred3(t), hex(rgba)]);
    }
    return out;
  }

  function gradienteDe(ref, r) { return gradiente(propsDe(ref, r)); }

  function gradienteDaTextura(ref, r, allowHdr) {
    var t = subDe(ref, r);
    return t ? gradiente(propsDe(t.props.gradient, r), allowHdr && t.props.use_hdr === true) : null;
  }

  function gradiente2D(p, r) {
    return {
      gradient: gradienteDe(p.gradient, r),
      from: opt(p.fill_from, [0, 0]),
      to: opt(p.fill_to, [1, 0]),
      repeat: opt(p.repeat, 0),
    };
  }

  // ---------- Materiais, uniforms e meshes ----------

  function recurso(ref, r) {
    if (ref.ref === "ext") return caminho(r.exts[ref.id].path);
    var s = r.subs[ref.id];
    switch (s.tipo) {
      case "CompressedTexture2D": return caminho(s.props.load_path);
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

  function uniformes(props, r) {
    var out = {}, pre = "shader_parameter/";
    Object.keys(props).forEach(function (k) {
      if (k.indexOf(pre) === 0) out[k.slice(pre.length)] = valorDe(props[k], r);
    });
    return out;
  }

  function nomeDoShader(ref, r) {
    return ref.ref === "ext" ? nomeDoArquivo(r.exts[ref.id].path) : ref.id;
  }

  // Código GLSL do shader de um ShaderMaterial: VisualShader inline, ou o .tres lido por ler (res://).
  function codigoDoShader(ref, r) {
    if (ref.ref === "sub") return r.subs[ref.id].props.code;
    var res = r.exts[ref.id].path;
    if (!r.ler) throw new Error("shader " + nomeDoArquivo(res) + ": sem leitor de recursos (ler)");
    return tscn.indexar(r.ler(res)).recurso.code;
  }

  // ---------- Shaders: VisualShader do Godot -> shader portado (shaders/godot_*.fs) ----------

  // Valor de um padrão GLSL: vec2(1.0, 2.0) -> [1, 2]; 0.0 -> 0.
  function valorGlsl(s) {
    var v = /^vec[234]\((.*)\)$/.exec(s.trim());
    return v ? v[1].split(",").map(Number) : Number(s);
  }

  // Declarações `uniform tipo nome [: hint] [= padrão];` do código: nomes e padrões (só os que têm `= valor`).
  function uniformesDoCodigo(codigo) {
    var re = /uniform\s+\w+\s+(\w+)\s*(?::[^=;]*)?(?:=\s*([^;]+))?;/g, m, nomes = [], padroes = {};
    while ((m = re.exec(codigo))) {
      nomes.push(m[1]);
      if (m[2] !== undefined) padroes[m[1]] = valorGlsl(m[2]);
    }
    return { nomes: nomes, padroes: padroes };
  }

  // render_mode: blend (padrão mix) e cull (padrão back, como o Godot).
  function modoDoRender(codigo) {
    var m = /render_mode\s+([^;]*);/.exec(codigo);
    var modos = m ? m[1].split(",").map(function (s) { return s.trim(); }) : [];
    var tem = function (nome) { return modos.indexOf(nome) >= 0; };
    return {
      blend: tem("blend_add") ? "add" : tem("blend_sub") ? "sub" : tem("blend_mul") ? "mul" : "mix",
      cull: tem("cull_disabled") ? "disabled" : tem("cull_front") ? "front" : "back",
    };
  }

  // Só o vertex conta: a matriz de billboard vem de INV_VIEW_MATRIX.
  function billboardDoCodigo(codigo) {
    var v = codigo.indexOf("void vertex"), f = codigo.indexOf("void fragment");
    var vertice = v < 0 ? "" : codigo.slice(v, f > v ? f : undefined);
    return vertice.indexOf("INV_VIEW_MATRIX") >= 0 ? "particles" : "none";
  }

  // Classifica o código de um VisualShader pelo conjunto exato de uniforms declarados. Outro conjunto é erro.
  function classificarShader(codigo, nome) {
    var u = uniformesDoCodigo(codigo), chave = u.nomes.slice().sort().join(","), shader = null;
    Object.keys(PORTADOS).forEach(function (s) { if (PORTADOS[s].join(",") === chave) shader = s; });
    if (!shader) throw new Error("shader " + nome + ": uniforms [" + u.nomes.join(", ") + "] não são de nenhum shader portado");
    var modo = modoDoRender(codigo);
    return { shader: shader, blend: modo.blend, cull: modo.cull, billboard: billboardDoCodigo(codigo), defaults: u.padroes };
  }

  // ShaderMaterial: o shader portado, com os padrões do código e os valores da instância por cima.
  function materialDeShader(p, r) {
    var c = classificarShader(codigoDoShader(p.shader, r), nomeDoShader(p.shader, r));
    return {
      shader: c.shader,
      uniforms: Object.assign({}, c.defaults, uniformes(p, r)),
      blend: c.blend,
      cull: c.cull,
      billboard: c.billboard,
      priority: opt(p.render_priority, 0),
    };
  }

  function material(ref, r) {
    var s = subDe(ref, r) || { tipo: "StandardMaterial3D", props: {} }, p = s.props;
    if (s.tipo === "ShaderMaterial") return materialDeShader(p, r);
    var m = {
      blend: BLEND[opt(p.blend_mode, 0)],
      billboard: BILLBOARD[opt(p.billboard_mode, 0)],
      cull: CULL[opt(p.cull_mode, 0)],
      priority: opt(p.render_priority, 0),
    };
    if (p.albedo_texture) m.texture = valorDe(p.albedo_texture, r);
    if (p.vertex_color_is_srgb === true) m.vertex_srgb = true; // H1: a cor do vértice é sRGB (só com color_space linear)
    return m;
  }

  function desenho(ref, r) {
    if (!ref) return null;
    if (ref.ref === "ext") return { mesh: caminho(r.exts[ref.id].path) };
    var s = subDe(ref, r);
    return s && s.tipo === "QuadMesh" ? { mesh: "quad", size: opt(s.props.size, [1, 1]) } : null;
  }

  // ---------- Camadas ----------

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

  // Faixa com a curva da propriedade <nome>_curve (radial_accel_curve, damping_curve); sem ela, só min e max.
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
      life_random: opt(pm.lifetime_randomness, 0), // do ParticleProcessMaterial, não do nó
      one_shot: p.one_shot === true,
      explosiveness: opt(p.explosiveness, 0),
      randomness: opt(p.randomness, 0),
      local_coords: p.local_coords === true,
      draw: desenho(p.draw_pass_1, r),
      material: material(p.material_override, r),
    };
    return Object.assign(c, movimento(pm, r, Boolean(p.process_material)));
  }

  function ehTrilha(no, r) {
    var sc = no.props.script;
    return !!sc && sc.ref === "ext" && /GPUTrail3D\.gd$/.test(r.exts[sc.id].path);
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

  // ---------- Transform e chão (matemática do Transform3D: base por linhas + origem) ----------

  function matriz(v) {
    if (!v) return IDENTIDADE;
    return { b: v.slice(0, 9), o: v.slice(9, 12) };
  }

  function multiplicar(A, B) {
    var out = [];
    for (var i = 0; i < 3; i++) {
      for (var j = 0; j < 3; j++) {
        out.push(A[3 * i] * B[j] + A[3 * i + 1] * B[3 + j] + A[3 * i + 2] * B[6 + j]);
      }
    }
    return out;
  }

  // P composto com C: o filho em coordenadas do pai.
  function compor(P, C) {
    var o = [0, 1, 2].map(function (i) {
      return P.b[3 * i] * C.o[0] + P.b[3 * i + 1] * C.o[1] + P.b[3 * i + 2] * C.o[2] + P.o[i];
    });
    return { b: multiplicar(P.b, C.b), o: o };
  }

  // Transform no mundo: compõe com os pais; o nó raiz não entra.
  function mundo(no, r) {
    if (no.pai === undefined) return IDENTIDADE;
    var local = matriz(no.props.transform);
    if (no.pai === ".") return local;
    var pai = r.porCaminho[no.pai];
    return pai ? compor(mundo(pai, r), local) : local;
  }

  // Limpa o ruído de ponto flutuante da composição (sem mudar valores já escritos com até 12 dígitos).
  function limpar(x) { return Number(x.toPrecision(12)); }

  function transformacao(no, r) {
    var w = mundo(no, r);
    return w.b.concat(w.o).map(limpar);
  }

  // Topo da caixa no mundo: origem.y + meia altura (size.y / 2) pela escala y da base composta.
  function chao(caixa, r) {
    var w = mundo(caixa, r), tam = opt(caixa.props.size, [2, 2, 2]);
    return limpar(w.o[1] + w.b[4] * tam[1] / 2);
  }

  // Raiz com ProjectileMove.gd: anda para -Z (o FORWARD do Godot) a `speed` por segundo; outra raiz não anda.
  // speed precisa ser finito e diferente de 0 (C-09).
  function velocidadeDaRaiz(raiz, r) {
    var sc = raiz && raiz.props.script;
    if (!sc || sc.ref !== "ext" || !/ProjectileMove\.gd$/.test(r.exts[sc.id].path)) return null;
    var speed = opt(raiz.props.speed, 10); // 10 é o padrão de ProjectileMove.gd (speed = 10.0)
    if (!Number.isFinite(speed) || speed === 0) throw new Error("ProjectileMove: speed " + speed + " inválido (finito e diferente de 0)");
    return [0, 0, 0 - speed];
  }

  // ProjectileMove.gd: os rastros de `trails` ficam parados (speed_scale = 0) por delay_trails_start segundos e depois
  // andam (speed_scale = 1). Na nossa simulação isso é começar mais tarde: o start do rastro soma o atraso em quadros.
  function atrasoDosRastros(raiz, r, nome) {
    var sc = raiz && raiz.props.script;
    if (!sc || sc.ref !== "ext" || !/ProjectileMove\.gd$/.test(r.exts[sc.id].path)) return 0;
    var lista = raiz.props.trails || [];
    return lista.indexOf(nome) >= 0 ? quadros(opt(raiz.props.delay_trails_start, 0.1)) : 0;
  }

  // Nó com instance=: as camadas do .tscn instanciado, com prefixo do nó e o transform da instância por fora.
  // shortcut: instância sem transform usa a identidade, não o da raiz do prefab; ler a raiz se algum prefab tiver.
  function camadasDaInstancia(no, r) {
    var P = transformacao(no, r);
    return prefab.camadasDe(no.nome, r.exts[no.instancia.id].path, r, importarTscn).map(function (c) {
      return Object.assign({}, c, { name: no.nome + "/" + c.name, transform: prefab.transformar(P, c.transform) });
    });
  }

  function ehInstancia(no, r) {
    var ref = no.instancia;
    return !!ref && ref.ref === "ext" && /\.tscn$/.test(r.exts[ref.id].path) && no.props.visible !== false;
  }

  // Objeto do efeito a partir do texto de um .tscn. Só o GPUParticles3D, o trail e a instância de .tscn viram camada.
  // ler(res://...) devolve o texto de um arquivo do projeto (os .tres de shader); sem ele, shader externo é erro.
  // pilha: caminhos dos prefabs que contêm este arquivo (ciclo e profundidade, em godot_prefab.js).
  function importarTscn(texto, id, ler, pilha) {
    var r = tscn.indexar(texto);
    r.ler = ler;
    r.pilha = pilha || [];
    var raiz = r.nos.find(function (n) { return n.pai === undefined; });
    var atrasos = (raiz && raiz.props.delays) || {};
    var camadas = [];
    r.nos.forEach(function (no) {
      if (no.pai === undefined) return;
      var inicio = quadros(atrasos[no.nome] || 0);
      if (ehTrilha(no, r)) camadas.push(camadaTrilha(no, r, inicio + atrasoDosRastros(raiz, r, no.nome)));
      else if (no.tipo === "GPUParticles3D") camadas.push(camadaParticulas(no, r, inicio));
      else if (ehInstancia(no, r)) camadas = camadas.concat(camadasDaInstancia(no, r));
    });
    var fim = camadas.reduce(function (m, c) { return Math.max(m, c.start + c.life); }, 60);
    var e = { id: id, duration: fim, seed: 1, color_space: "linear", layers: camadas };
    var caixa = r.nos.find(function (n) { return n.tipo === "GPUParticlesCollisionBox3D"; });
    if (caixa) e.floor = chao(caixa, r);
    var vel = velocidadeDaRaiz(raiz, r);
    if (vel) {
      e.motion = { velocity: vel };
      prefab.componer(e, raiz, r, importarTscn);
    }
    var glow = glowMod.ambiente(r, subDe);
    if (glow) e.glow = glow;
    var cam = camera.daCena(r, mundo);
    if (cam) e.camera = cam;
    return e;
  }

  return { importarTscn: importarTscn, classificarShader: classificarShader };
})();

if (typeof module !== "undefined") module.exports = GodotImport;
