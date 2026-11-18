// Fase 6D: classificação de VisualShader do Godot e conversão de ShaderMaterial para shaders/godot_*.fs.
var GodotShader = (function () {
  var tscn = typeof module !== "undefined" ? require("./godot_tscn.js") : GodotTscn;
  // Shaders portados (shaders/godot_*.fs) e os uniforms declarados no código de cada VisualShader que eles cobrem.
  var PORTADOS = {
    godot_scroll: ["MainTex", "Mask", "Speed"],
    godot_dissolve: ["DissolveAmount", "DissolveSpeed", "DissolveTex", "DissolveTiling", "MainTex"],
  };

  function nomeDoArquivo(res) { return res.split("/").pop().replace(/\.[^.]+$/, ""); }

  function uniformes(props, r, valorDe) {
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
  function materialDeShader(p, r, valorDe, priority) {
    var c = classificarShader(codigoDoShader(p.shader, r), nomeDoShader(p.shader, r));
    return {
      shader: c.shader,
      uniforms: Object.assign({}, c.defaults, uniformes(p, r, valorDe)),
      blend: c.blend,
      cull: c.cull,
      billboard: c.billboard,
      priority: priority,
    };
  }

  return { classificarShader: classificarShader, materialDeShader: materialDeShader };
})();

if (typeof module !== "undefined") module.exports = GodotShader;
