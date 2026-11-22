var GodotExport = (function () {
  var T = typeof module !== "undefined" ? require("./godot_export_tscn.js") : GodotExportTscn;
  var SH = typeof module !== "undefined" ? require("./godot_export_shader.js") : GodotExportShader;
  var FPS = 60;
  var BLEND = { mix: 0, add: 1, sub: 2, mul: 3 };
  var BILLBOARD = { none: 0, enabled: 1, fixed_y: 2, particles: 3 };
  var CULL = { back: 0, front: 1, disabled: 2 };
  var EMISSAO = { point: 0, sphere: 1, sphere_surface: 2, box: 3 };

  function opt(v, padrao) { return v === undefined ? padrao : v; }

  function destinoAsset(rel) {
    var limpo = String(rel).replace(/^\/+/, "");
    return limpo.indexOf("demo/") === 0 ? limpo.slice(5) : limpo;
  }

  function caminhoRes(rel, opcoes) {
    var pre = (opcoes && opcoes.prefixoRes) || "res://";
    var dest = destinoAsset(rel);
    if (opcoes && opcoes.coletar && !opcoes.coletar.vistos[dest]) {
      opcoes.coletar.vistos[dest] = true;
      opcoes.coletar.lista.push({ origem: String(rel).replace(/^\/+/, ""), destino: dest });
    }
    return pre + dest;
  }

  function faixaDe(v, padrao) {
    if (v === undefined) return { min: padrao, max: padrao };
    if (typeof v === "number") return { min: v, max: v };
    return { min: opt(v.min, padrao), max: opt(v.max, padrao) };
  }

  function curvaSub(doc, pontos) {
    if (!Array.isArray(pontos) || pontos.length === 0) {
      throw new Error("curva vazia na exportação");
    }
    var minY = Infinity, maxY = -Infinity, dados = [], n = pontos.length;
    for (var i = 0; i < n; i++) {
      var x = pontos[i][0], y = pontos[i][1];
      if (y < minY) minY = y;
      if (y > maxY) maxY = y;
      var esq = i > 0 ? (y - pontos[i - 1][1]) / (x - pontos[i - 1][0]) : 0;
      var dir = i < n - 1 ? (pontos[i + 1][1] - y) / (pontos[i + 1][0] - x) : 0;
      dados.push(T.vec2([x, y]) + ", " + T.flut(esq) + ", " + T.flut(dir) + ", 1, 1");
    }
    var linhas = [];
    if (minY < 0 || maxY > 1) {
      linhas.push("_limits = [" + T.flut(Math.min(0, minY)) + ", " + T.flut(Math.max(1, maxY)) + ", 0.0, 1.0]");
    }
    linhas.push("_data = [" + dados.join(", ") + "]");
    linhas.push("point_count = " + n);
    return doc.sub("Curve", linhas);
  }

  function curvaTexturaSub(doc, pontos) {
    var cRef = curvaSub(doc, pontos);
    return doc.sub("CurveTexture", ["curve = " + cRef]);
  }

  function curvaXyzSub(doc, curvas) {
    if (!Array.isArray(curvas) || curvas.length !== 3) {
      throw new Error("curve_xyz exige exatamente 3 curvas");
    }
    var cx = curvaSub(doc, curvas[0]);
    var cy = curvaSub(doc, curvas[1]);
    var cz = curvaSub(doc, curvas[2]);
    return doc.sub("CurveXYZTexture", [
      "curve_x = " + cx,
      "curve_y = " + cy,
      "curve_z = " + cz,
    ]);
  }

  function gradienteSub(doc, paradas) {
    if (!Array.isArray(paradas) || paradas.length === 0) {
      throw new Error("color_ramp vazio na exportação");
    }
    var offsets = [], cores = [];
    paradas.forEach(function (p) {
      offsets.push(p[0]);
      var rgba = T.hexParaRgba(p[1]);
      cores.push(rgba[0], rgba[1], rgba[2], rgba[3]);
    });
    var gRef = doc.sub("Gradient", [
      "offsets = " + T.packedFloat(offsets),
      "colors = " + T.packedColor(cores),
    ]);
    return doc.sub("GradientTexture1D", ["gradient = " + gRef]);
  }

  function materialSub(doc, mat, opcoes) {
    var m = mat || {};
    if (m.shader) {
      return SH.materialShaderSub(doc, m, function (rel) { return caminhoRes(rel, opcoes); });
    }
    var blend = BLEND[opt(m.blend, "mix")];
    var bb = BILLBOARD[opt(m.billboard, "none")];
    var cull = CULL[opt(m.cull, "back")];
    if (blend === undefined) throw new Error("blend inválido: " + m.blend);
    if (bb === undefined) throw new Error("billboard inválido: " + m.billboard);
    if (cull === undefined) throw new Error("cull inválido: " + m.cull);
    var linhas = [];
    if (m.priority) linhas.push("render_priority = " + T.inteiro(m.priority));
    linhas.push("transparency = 1");
    if (blend !== 0) linhas.push("blend_mode = " + blend);
    if (cull !== 0) linhas.push("cull_mode = " + cull);
    linhas.push("shading_mode = 0");
    linhas.push("vertex_color_use_as_albedo = true");
    if (m.vertex_srgb === true) linhas.push("vertex_color_is_srgb = true");
    if (m.texture) linhas.push("albedo_texture = " + doc.ext("Texture2D", caminhoRes(m.texture, opcoes)));
    if (bb !== 0) {
      linhas.push("billboard_mode = " + bb);
      linhas.push("billboard_keep_scale = true");
    }
    return doc.sub("StandardMaterial3D", linhas);
  }

  function desenhoRef(doc, draw, opcoes) {
    var d = draw || { mesh: "quad", size: [1, 1] };
    if (!d.mesh || d.mesh === "quad") {
      var sz = d.size || [1, 1];
      return doc.sub("QuadMesh", ["size = " + T.vec2(sz)]);
    }
    return doc.ext("ArrayMesh", caminhoRes(d.mesh, opcoes));
  }

  function addEmissao(linhas, em) {
    var e = em || { shape: "point" };
    var cod = EMISSAO[opt(e.shape, "point")];
    if (cod === undefined) throw new Error("emission.shape inválido: " + e.shape);
    if (cod !== 0) linhas.push("emission_shape = " + cod);
    if (cod === 1 || cod === 2) linhas.push("emission_sphere_radius = " + T.num(opt(e.radius, 1)));
    if (cod === 3) linhas.push("emission_box_extents = " + T.vec3(e.extents || [1, 1, 1]));
    if (e.scale) linhas.push("emission_shape_scale = " + T.vec3(e.scale));
  }

  function addTurbulencia(linhas, turb) {
    if (!turb) return;
    var inf = faixaDe(turb.influence, 0.1);
    linhas.push("turbulence_enabled = true");
    linhas.push("turbulence_noise_strength = " + T.num(opt(turb.strength, 1)));
    linhas.push("turbulence_noise_scale = " + T.num(opt(turb.scale, 9)));
    linhas.push("turbulence_noise_speed = " + T.vec3(turb.speed || [0, 0, 0]));
    linhas.push("turbulence_noise_speed_random = " + T.num(opt(turb.speed_random, 0.2)));
    linhas.push("turbulence_influence_min = " + T.num(inf.min));
    linhas.push("turbulence_influence_max = " + T.num(inf.max));
  }

  function addColisao(linhas, col) {
    if (!col) return;
    linhas.push("collision_mode = 1");
    linhas.push("collision_friction = " + T.num(opt(col.friction, 0)));
    linhas.push("collision_bounce = " + T.num(opt(col.bounce, 0)));
  }

  function addFaixaCurva(doc, linhas, chave, val) {
    if (val === undefined) return;
    var f = faixaDe(val, 0);
    linhas.push(chave + "_min = " + T.num(f.min));
    linhas.push(chave + "_max = " + T.num(f.max));
    if (val && val.curve) linhas.push(chave + "_curve = " + curvaTexturaSub(doc, val.curve));
  }

  function addEscala(doc, linhas, esc) {
    var f = faixaDe(esc, 1);
    linhas.push("scale_min = " + T.num(f.min));
    linhas.push("scale_max = " + T.num(f.max));
    if (esc && esc.curve_xyz) {
      linhas.push("scale_curve = " + curvaXyzSub(doc, esc.curve_xyz));
    } else if (esc && esc.curve) {
      linhas.push("scale_curve = " + curvaTexturaSub(doc, esc.curve));
    }
  }

  function processoSub(doc, c) {
    var linhas = [];
    if (c.life_random) linhas.push("lifetime_randomness = " + T.num(c.life_random));
    if (c.align_y === true) linhas.push("particle_flag_align_y = true");
    addEmissao(linhas, c.emission);
    linhas.push("direction = " + T.vec3(c.direction || [1, 0, 0]));
    linhas.push("spread = " + T.num(opt(c.spread, 45)));
    var vel = faixaDe(c.speed, 0);
    linhas.push("initial_velocity_min = " + T.num(vel.min));
    linhas.push("initial_velocity_max = " + T.num(vel.max));
    linhas.push("gravity = " + T.vec3(c.gravity || [0, -9.8, 0]));
    addFaixaCurva(doc, linhas, "radial_accel", c.radial_accel);
    addFaixaCurva(doc, linhas, "damping", c.damping);
    if (c.angle !== undefined) {
      var ang = faixaDe(c.angle, 0);
      linhas.push("angle_min = " + T.num(ang.min));
      linhas.push("angle_max = " + T.num(ang.max));
    }
    addEscala(doc, linhas, c.scale);
    linhas.push("color = " + T.cor(c.color || [1, 1, 1, 1]));
    if (c.color_ramp) linhas.push("color_ramp = " + gradienteSub(doc, c.color_ramp));
    if (c.alpha_curve) linhas.push("alpha_curve = " + curvaTexturaSub(doc, c.alpha_curve));
    addTurbulencia(linhas, c.turbulence);
    addColisao(linhas, c.collision);
    return doc.sub("ParticleProcessMaterial", linhas);
  }

  var SCRIPT_CONTROLE = [
    "extends Node3D",
    "",
    "@export var delays: Dictionary = {}",
    "@export var ends: Dictionary = {}",
    "@export var velocity: Vector3 = Vector3.ZERO",
    "",
    "func _ready():",
    "\tplay()",
    "",
    "func _physics_process(delta: float):",
    "\tif velocity != Vector3.ZERO and has_node(\"Mover\"):",
    "\t\t$Mover.position += velocity * delta",
    "",
    "func _coletar_particulas() -> Array:",
    "\tvar lista: Array = []",
    "\tfor c in get_children():",
    "\t\tif c is GPUParticles3D:",
    "\t\t\tlista.append(c)",
    "\tif has_node(\"Mover\"):",
    "\t\tfor c in $Mover.get_children():",
    "\t\t\tif c is GPUParticles3D:",
    "\t\t\t\tlista.append(c)",
    "\treturn lista",
    "",
    "func play():",
    "\tif has_node(\"Mover\"):",
    "\t\t$Mover.position = Vector3.ZERO",
    "\tfor ps in _coletar_particulas():",
    "\t\tps.visible = true",
    "\t\tvar delay = float(delays.get(ps.name, 0.0))",
    "\t\tvar fim = float(ends.get(ps.name, 0.0))",
    "\t\tif delay > 0.0:",
    "\t\t\t_play_delayed(ps, delay)",
    "\t\telse:",
    "\t\t\tps.restart()",
    "\t\t\tps.emitting = true",
    "\t\tif fim > 0.0:",
    "\t\t\t_stop_at(ps, fim)",
    "",
    "func _play_delayed(ps: GPUParticles3D, delay: float):",
    "\tps.emitting = false",
    "\tawait get_tree().create_timer(delay).timeout",
    "\tps.restart()",
    "\tps.emitting = true",
    "",
    "func _stop_at(ps: GPUParticles3D, fim: float):",
    "\tawait get_tree().create_timer(fim).timeout",
    "\tps.emitting = false",
    "\tps.visible = false",
  ].join("\n");

  function addCamada(doc, c, seedRaiz, opcoes) {
    var matRef = materialSub(doc, c.material, opcoes);
    var pmRef = processoSub(doc, c);
    var drawRef = desenhoRef(doc, c.draw, opcoes);
    var linhas = [];
    if (c.transform) linhas.push("transform = " + T.transform(c.transform));
    linhas.push("material_override = " + matRef);
    if ((c.start || 0) > 0) linhas.push("emitting = false");
    linhas.push("amount = " + T.inteiro(opt(c.amount, 8)));
    linhas.push("lifetime = " + T.num(opt(c.life, FPS) / FPS));
    if (c.one_shot === true) linhas.push("one_shot = true");
    if (c.explosiveness) linhas.push("explosiveness = " + T.num(c.explosiveness));
    if (c.randomness) linhas.push("randomness = " + T.num(c.randomness));
    if (c.local_coords === true) linhas.push("local_coords = true");
    linhas.push("fixed_fps = " + FPS);
    var semente = c.seed !== undefined ? c.seed : seedRaiz;
    if (semente !== undefined) {
      linhas.push("seed = " + T.inteiro(semente));
      linhas.push("use_fixed_seed = true");
    }
    linhas.push("process_material = " + pmRef);
    linhas.push("draw_pass_1 = " + drawRef);
    doc.no(c.name, "GPUParticles3D", c.pai || ".", linhas);
  }

  function norm(v) {
    var l = Math.sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (!(l > 1e-9)) throw new Error("vetor nulo na câmera");
    return [v[0] / l, v[1] / l, v[2] / l];
  }

  function cross(a, b) {
    return [
      a[1] * b[2] - a[2] * b[1],
      a[2] * b[0] - a[0] * b[2],
      a[0] * b[1] - a[1] * b[0],
    ];
  }

  function addCamera(doc, cam) {
    if (!cam) return;
    var p = cam.position, a = cam.target;
    var z = norm([p[0] - a[0], p[1] - a[1], p[2] - a[2]]);
    var up = Math.abs(z[1]) > 0.9999 ? [0, 0, -1] : [0, 1, 0];
    var x = norm(cross(up, z));
    var y = cross(z, x);
    var t = [x[0], y[0], z[0], x[1], y[1], z[1], x[2], y[2], z[2], p[0], p[1], p[2]];
    var linhas = ["transform = " + T.transform(t), "current = true"];
    if (cam.fov !== undefined) linhas.push("fov = " + T.num(cam.fov));
    doc.no("Camera3D", "Camera3D", ".", linhas);
  }

  function addGlow(doc, glow) {
    if (!glow || glow.enabled !== true) return;
    if (glow.blend !== undefined && glow.blend !== 0) {
      throw new Error("glow.blend " + glow.blend + " não suportado (só 0, aditivo)");
    }
    var niveis = glow.levels || [0, 0.8, 0.4, 0.1, 0, 0, 0];
    if (niveis.length !== 7) throw new Error("glow.levels exige 7 pesos na exportação");
    var linhas = ["glow_enabled = true"];
    for (var i = 0; i < 7; i++) {
      linhas.push("glow_levels/" + (i + 1) + " = " + T.num(niveis[i]));
    }
    linhas.push("glow_intensity = " + T.num(opt(glow.intensity, 0.3)));
    linhas.push("glow_blend_mode = 0");
    linhas.push("glow_hdr_threshold = " + T.num(opt(glow.threshold, 1)));
    linhas.push("glow_hdr_scale = " + T.num(opt(glow.scale, 2)));
    var envRef = doc.sub("Environment", linhas);
    doc.no("WorldEnvironment", "WorldEnvironment", ".", ["environment = " + envRef]);
  }

  function addChao(doc, floorY) {
    if (typeof floorY !== "number") return;
    var t = [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, floorY - 1, 0];
    doc.no("Floor", "GPUParticlesCollisionBox3D", ".", [
      "transform = " + T.transform(t),
      "size = Vector3(100, 2, 100)",
    ]);
  }

  function nomeNoGodot(bruto) {
    return String(bruto).replace(/[:/@."%]+/g, "_");
  }

  function validarMotion(motion) {
    if (motion === undefined || motion === null) return null;
    if (typeof motion !== "object" || !Array.isArray(motion.velocity) || motion.velocity.length !== 3) {
      throw new Error("motion.velocity inválido na exportação");
    }
    var ok = motion.velocity.every(function (v) { return typeof v === "number" && Number.isFinite(v); });
    if (!ok) throw new Error("motion.velocity inválido na exportação");
    return motion.velocity;
  }

  function validarCamada(c, idx, vistos, temMotion) {
    var nome = nomeNoGodot(c && c.name ? c.name : "Layer_" + (idx + 1));
    if (!c || c.type !== "particles3d") {
      throw new Error('camada "' + nome + '" (tipo ' + (c && c.type) + ") não suportada na exportação nativa v1");
    }
    var inicio = opt(c.start, 0);
    if (typeof inicio !== "number" || !Number.isFinite(inicio) || inicio < 0) {
      throw new Error('camada "' + nome + '": start inválido (' + inicio + ")");
    }
    if (c.end !== undefined && (typeof c.end !== "number" || !Number.isFinite(c.end) || c.end <= inicio)) {
      throw new Error('camada "' + nome + '": end inválido (' + c.end + ")");
    }
    if (c.follow !== undefined && typeof c.follow !== "boolean") {
      throw new Error('camada "' + nome + '": follow inválido');
    }
    var seguir = c.follow !== false;
    if (vistos[nome] || (temMotion && !seguir && nome === "Mover")) {
      throw new Error('nome de camada duplicado: "' + nome + '"');
    }
    vistos[nome] = true;
    var pai = temMotion && seguir ? "Mover" : ".";
    return Object.assign({}, c, { name: nome, start: inicio, follow: seguir, pai: pai });
  }

  function linhasRaiz(doc, camadas, vel) {
    var atrasos = [], fins = [];
    camadas.forEach(function (c) {
      if (c.start > 0) atrasos.push(T.texto(c.name) + ": " + T.num(c.start / FPS));
      if (c.end !== undefined) fins.push(T.texto(c.name) + ": " + T.num(c.end / FPS));
    });
    if (!atrasos.length && !fins.length && !vel) return [];
    var linhas = ["script = " + doc.sub("GDScript", ["script/source = " + T.texto(SCRIPT_CONTROLE)])];
    if (atrasos.length) linhas.push("delays = { " + atrasos.join(", ") + " }");
    if (fins.length) linhas.push("ends = { " + fins.join(", ") + " }");
    if (vel) linhas.push("velocity = " + T.vec3(vel));
    return linhas;
  }

  function exportarTscn(efeito, opcoes) {
    if (!efeito || typeof efeito !== "object") throw new Error("efeito inválido");
    if (efeito.color_space !== "linear") {
      throw new Error('exportação Godot v1 exige color_space: "linear"');
    }
    var vel = validarMotion(efeito.motion);
    if (!Array.isArray(efeito.layers) || efeito.layers.length === 0) {
      throw new Error("efeito sem camadas para exportar");
    }
    var doc = T.criarDoc(), vistos = {};
    var camadas = efeito.layers.map(function (c, i) { return validarCamada(c, i, vistos, Boolean(vel)); });
    doc.no(efeito.id || "VfxEffect", "Node3D", undefined, linhasRaiz(doc, camadas, vel));
    if (vel) doc.no("Mover", "Node3D", ".", []);
    camadas.forEach(function (c) { addCamada(doc, c, efeito.seed, opcoes); });
    addChao(doc, efeito.floor);
    addGlow(doc, efeito.glow);
    addCamera(doc, efeito.camera);
    return doc.serializar();
  }

  function exportarComAssets(efeito, opcoes) {
    var coletar = { vistos: {}, lista: [] };
    var opc = Object.assign({}, opcoes, { coletar: coletar });
    return { tscn: exportarTscn(efeito, opc), assets: coletar.lista };
  }

  return { exportarTscn: exportarTscn, exportarComAssets: exportarComAssets };
})();

if (typeof module !== "undefined") module.exports = GodotExport;
