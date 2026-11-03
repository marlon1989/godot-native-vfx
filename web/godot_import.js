// Fase 6A: importa o texto de um .tscn do Godot 4.4 e devolve o objeto do efeito (JSON do VFX).
// Funções puras: sem DOM e sem fs. Regras e defaults: PLANO_VFX.md, "Fase 6: formato 3D".
var GodotImport = (function () {
  var FPS = 60;
  var BLEND = ["mix", "add", "sub", "mul"];
  var BILLBOARD = ["none", "enabled", "fixed_y", "particles"];
  var CULL = ["back", "front", "disabled"];
  var COR_PADRAO = [0, 0, 0, 1, 1, 1, 1, 1]; // gradiente padrão do Godot: preto opaco -> branco opaco
  var IDENTIDADE = { b: [1, 0, 0, 0, 1, 0, 0, 0, 1], o: [0, 0, 0] };
  var ESCAPES = { n: "\n", t: "\t" };

  // ---------- Parser do texto de cena ----------

  // Saldo de ( [ { fora de strings; uma string aberta conta como nível (code = "..." tem quebras de linha).
  function saldo(s) {
    var d = 0, str = false;
    for (var i = 0; i < s.length; i++) {
      var c = s[i];
      if (str) { if (c === "\\") i++; else if (c === '"') str = false; }
      else if (c === '"') str = true;
      else if (c === "(" || c === "[" || c === "{") d++;
      else if (c === ")" || c === "]" || c === "}") d--;
    }
    return str ? d + 1 : d;
  }

  // Seções: {cab: texto entre colchetes, linhas: ["chave = valor", ...]}. Valores multilinha são juntados.
  function secoes(texto) {
    var out = [], atual = null, pend = null;
    texto.split("\n").forEach(function (bruta) {
      var t = bruta.trim();
      if (pend !== null) {
        pend += "\n" + bruta; // linha crua: dentro de code = "..." a indentação é conteúdo
        if (saldo(pend) <= 0) { atual.linhas.push(pend); pend = null; }
      } else if (t === "") {
        return;
      } else if (t[0] === "[" && saldo(t) === 0) {
        atual = { cab: t.slice(1, -1), linhas: [] };
        out.push(atual);
      } else if (saldo(t) > 0) {
        pend = t;
      } else {
        atual.linhas.push(t);
      }
    });
    return out;
  }

  // Atributos do cabeçalho: name="X", type="Y", parent=".", id=ID, node_paths=PackedStringArray("a").
  function atributos(cab) {
    var out = {}, re = /(\w+)=("(?:[^"\\]|\\.)*"|[^\s"(]+(?:\([^)]*\))?)/g, m;
    while ((m = re.exec(cab))) {
      out[m[1]] = m[2][0] === '"' ? m[2].slice(1, -1) : m[2];
    }
    return out;
  }

  function lerValor(s) { return valorEm({ s: s, i: 0 }); }

  function pular(p) { while (p.i < p.s.length && /\s/.test(p.s[p.i])) p.i++; }

  function valorEm(p) {
    pular(p);
    var c = p.s[p.i];
    if (c === '"') return texto(p);
    if (c === "&") { p.i++; return texto(p); } // StringName
    if (c === "[") return itens(p, "]");
    if (c === "{") return dicionario(p);
    if (c !== undefined && /[-+.\d]/.test(c)) return numero(p);
    return identificador(p);
  }

  function texto(p) {
    if (p.s[p.i] !== '"') throw new Error("string esperada na posição " + p.i);
    var out = "";
    for (p.i++; p.i < p.s.length && p.s[p.i] !== '"'; p.i++) {
      if (p.s[p.i] === "\\") { p.i++; out += ESCAPES[p.s[p.i]] || p.s[p.i]; }
      else out += p.s[p.i];
    }
    if (p.i >= p.s.length) throw new Error("string sem fechamento");
    p.i++;
    return out;
  }

  function numero(p) {
    var m = /^[-+]?(\d+\.?\d*|\.\d+)([eE][-+]?\d+)?/.exec(p.s.slice(p.i));
    if (!m) throw new Error("número inválido na posição " + p.i);
    p.i += m[0].length;
    return Number(m[0]);
  }

  // true, false, null ou Nome(args): SubResource("id"), ExtResource("id"), Vector2(...), Transform3D(...)...
  function identificador(p) {
    var m = /^[A-Za-z_]\w*/.exec(p.s.slice(p.i));
    if (!m) throw new Error("valor inesperado na posição " + p.i + ": " + p.s.slice(p.i, p.i + 20));
    p.i += m[0].length;
    var nome = m[0];
    if (nome === "true") return true;
    if (nome === "false") return false;
    if (nome === "null") return null;
    if (p.s[p.i] !== "(") throw new Error("identificador inesperado: " + nome);
    return construir(nome, itens(p, ")"));
  }

  function construir(nome, args) {
    if (nome === "SubResource") return { ref: "sub", id: args[0] };
    if (nome === "ExtResource") return { ref: "ext", id: args[0] };
    if (nome === "NodePath") return args[0];
    return args;
  }

  // Itens até o fechamento; "chave: valor" vira {chave, valor} (dicionários e Object(...)).
  function itens(p, fim) {
    var out = [];
    p.i++;
    for (;;) {
      pular(p);
      var c = p.s[p.i];
      if (c === undefined) throw new Error("fechamento " + fim + " ausente");
      if (c === fim) { p.i++; return out; }
      if (c === ",") { p.i++; continue; }
      var v = valorEm(p);
      pular(p);
      if (p.s[p.i] === ":") { p.i++; out.push({ chave: v, valor: valorEm(p) }); }
      else out.push(v);
    }
  }

  function dicionario(p) {
    var o = {};
    itens(p, "}").forEach(function (it) { o[it.chave] = it.valor; });
    return o;
  }

  function propriedades(sec) {
    var o = {};
    sec.linhas.forEach(function (st) {
      var k = st.indexOf("=");
      o[st.slice(0, k).trim()] = lerValor(st.slice(k + 1));
    });
    return o;
  }

  // Caminho do nó na cena: "." para a raiz; "Pai/Filho" para os demais (como o atributo parent).
  function caminhoDoNo(no) {
    if (no.pai === undefined) return ".";
    return no.pai === "." ? no.nome : no.pai + "/" + no.nome;
  }

  function indexar(texto) {
    var r = { nos: [], subs: {}, exts: {}, porCaminho: {} };
    secoes(texto).forEach(function (sec) {
      var tipo = sec.cab.split(" ")[0], at = atributos(sec.cab);
      if (tipo === "node") {
        var no = { nome: at.name, tipo: at.type, pai: at.parent, props: propriedades(sec) };
        r.nos.push(no);
        r.porCaminho[caminhoDoNo(no)] = no;
      } else if (tipo === "sub_resource") {
        r.subs[at.id] = { tipo: at.type, props: propriedades(sec) };
      } else if (tipo === "ext_resource") {
        r.exts[at.id] = { tipo: at.type, path: at.path };
      }
    });
    return r;
  }

  // ---------- Matemática do transform (base por linhas + origem) ----------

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

  // ---------- Recursos, caminhos e curvas ----------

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

  // ---------- Gradientes ----------

  function hex(c) {
    return "#" + c.slice(0, 4).map(function (v) {
      var n = Math.round(Math.min(Math.max(v, 0), 1) * 255);
      return (n < 16 ? "0" : "") + n.toString(16);
    }).join("");
  }

  // Gradient: colors são 4 floats por cor; sem offsets, as paradas se espalham de 0 a 1.
  function gradiente(props) {
    var cores = props.colors || COR_PADRAO, n = cores.length / 4, out = [];
    for (var i = 0; i < n; i++) {
      var t = props.offsets ? props.offsets[i] : (n > 1 ? i / (n - 1) : 0);
      out.push([arred3(t), hex(cores.slice(4 * i, 4 * i + 4))]);
    }
    return out;
  }

  function gradienteDe(ref, r) { return gradiente(propsDe(ref, r)); }

  function gradienteDaTextura(ref, r) {
    var t = subDe(ref, r);
    return t ? gradienteDe(t.props.gradient, r) : null;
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

  function shaderDe(ref, r) {
    return ref.ref === "ext" ? nomeDoArquivo(r.exts[ref.id].path) : ref.id;
  }

  function material(ref, r) {
    var s = subDe(ref, r) || { tipo: "StandardMaterial3D", props: {} }, p = s.props;
    if (s.tipo === "ShaderMaterial") return { shader: shaderDe(p.shader, r), uniforms: uniformes(p, r) };
    var m = {
      blend: BLEND[opt(p.blend_mode, 0)],
      billboard: BILLBOARD[opt(p.billboard_mode, 0)],
      cull: CULL[opt(p.cull_mode, 0)],
      priority: opt(p.render_priority, 0),
    };
    if (p.albedo_texture) m.texture = valorDe(p.albedo_texture, r);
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
      e.curve = curvaDaTextura(pm.scale_curve, r);
    }
    return e;
  }

  function emissao(pm) {
    var f = opt(pm.emission_shape, 0), raio = opt(pm.emission_sphere_radius, 1);
    if (f === 1) return { shape: "sphere", radius: raio };
    if (f === 2) return { shape: "sphere_surface", radius: raio };
    if (f === 3) return { shape: "box", extents: opt(pm.emission_box_extents, [1, 1, 1]) };
    return { shape: "point" };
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

  function movimento(pm, r) {
    var o = {
      emission: emissao(pm),
      direction: opt(pm.direction, [1, 0, 0]),
      spread: opt(pm.spread, 45),
      gravity: opt(pm.gravity, [0, -9.8, 0]),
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
      life_random: opt(p.lifetime_randomness, 0),
      one_shot: p.one_shot === true,
      explosiveness: opt(p.explosiveness, 0),
      randomness: opt(p.randomness, 0),
      local_coords: p.local_coords === true,
      draw: desenho(p.draw_pass_1, r),
      material: material(p.material_override, r),
    };
    return Object.assign(c, movimento(pm, r));
  }

  function ehTrilha(no, r) {
    var sc = no.props.script;
    return !!sc && sc.ref === "ext" && /GPUTrail3D\.gd$/.test(r.exts[sc.id].path);
  }

  function camadaTrilha(no, r, inicio) {
    var p = no.props, comprimento = opt(p.length, 100);
    var c = {
      type: "trail3d",
      name: no.nome,
      start: inicio,
      transform: transformacao(no, r),
      life: quadros(opt(p.lifetime, 1)),
      length: comprimento,
      length_seconds: arred3(opt(p.length_seconds, comprimento / FPS)),
      texture: p.texture ? valorDe(p.texture, r) : null,
      scroll: opt(p.scroll, [0, 0]),
      use_red_as_alpha: p.use_red_as_alpha === true,
      billboard: p.billboard === true,
    };
    if (p.color_ramp) c.color_ramp = gradienteDaTextura(p.color_ramp, r);
    if (p.curve) c.curve = curvaDaTextura(p.curve, r);
    return c;
  }

  // Topo da caixa no mundo: origem.y + meia altura (size.y / 2) pela escala y da base composta.
  function chao(caixa, r) {
    var w = mundo(caixa, r), tam = opt(caixa.props.size, [2, 2, 2]);
    return limpar(w.o[1] + w.b[4] * tam[1] / 2);
  }

  // Objeto do efeito a partir do texto de um .tscn. Só o GPUParticles3D e o trail viram camada.
  function importarTscn(texto, id) {
    var r = indexar(texto);
    var raiz = r.nos.find(function (n) { return n.pai === undefined; });
    var atrasos = (raiz && raiz.props.delays) || {};
    var camadas = [];
    r.nos.forEach(function (no) {
      if (no.pai === undefined) return;
      var inicio = quadros(atrasos[no.nome] || 0);
      if (ehTrilha(no, r)) camadas.push(camadaTrilha(no, r, inicio));
      else if (no.tipo === "GPUParticles3D") camadas.push(camadaParticulas(no, r, inicio));
    });
    var fim = camadas.reduce(function (m, c) { return Math.max(m, c.start + c.life); }, 60);
    var e = { id: id, duration: fim, seed: 1, layers: camadas };
    var caixa = r.nos.find(function (n) { return n.tipo === "GPUParticlesCollisionBox3D"; });
    if (caixa) e.floor = chao(caixa, r);
    return e;
  }

  return { importarTscn: importarTscn };
})();

if (typeof module !== "undefined") module.exports = GodotImport;
