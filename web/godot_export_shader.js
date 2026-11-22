var GodotExportShader = (function () {
  var T = typeof module !== "undefined" ? require("./godot_export_tscn.js") : GodotExportTscn;
  var BLEND = { mix: "blend_mix", add: "blend_add", sub: "blend_sub", mul: "blend_mul" };
  var CULL = { back: "cull_back", front: "cull_front", disabled: "cull_disabled" };
  var VERTEX_BILLBOARD = [
    "void vertex() {",
    "\tmat4 __wm = mat4(normalize(INV_VIEW_MATRIX[0]), normalize(INV_VIEW_MATRIX[1]), normalize(INV_VIEW_MATRIX[2]), MODEL_MATRIX[3]);",
    "\t__wm = __wm * mat4(vec4(cos(INSTANCE_CUSTOM.x), -sin(INSTANCE_CUSTOM.x), 0.0, 0.0), vec4(sin(INSTANCE_CUSTOM.x), cos(INSTANCE_CUSTOM.x), 0.0, 0.0), vec4(0.0, 0.0, 1.0, 0.0), vec4(0.0, 0.0, 0.0, 1.0));",
    "\t__wm = __wm * mat4(vec4(length(MODEL_MATRIX[0].xyz), 0.0, 0.0, 0.0), vec4(0.0, length(MODEL_MATRIX[1].xyz), 0.0, 0.0), vec4(0.0, 0.0, length(MODEL_MATRIX[2].xyz), 0.0), vec4(0.0, 0.0, 0.0, 1.0));",
    "\tMODELVIEW_MATRIX = VIEW_MATRIX * __wm;",
    "}",
  ].join("\n");

  var CORPO_SCROLL = [
    "uniform vec2 Speed = vec2(0.0, 0.0);",
    "uniform sampler2D MainTex;",
    "uniform sampler2D Mask;",
  ].join("\n");

  var FRAG_SCROLL = [
    "void fragment() {",
    "\tvec4 color = COLOR;",
    "\tfloat main_r = texture(MainTex, UV + TIME * Speed).r;",
    "\tfloat mask_r = texture(Mask, UV).r;",
    "\tALBEDO = color.rgb;",
    "\tALPHA = color.a * main_r * mask_r;",
    "}",
  ].join("\n");

  var CORPO_DISSOLVE = [
    "uniform sampler2D MainTex;",
    "uniform vec2 DissolveTiling = vec2(1.0, 1.0);",
    "uniform vec2 DissolveSpeed = vec2(0.0, 0.0);",
    "uniform sampler2D DissolveTex;",
    "uniform float DissolveAmount : hint_range(0.0, 1.0) = 0.0;",
  ].join("\n");

  var FRAG_DISSOLVE = [
    "void fragment() {",
    "\tvec4 main_tex = texture(MainTex, UV);",
    "\tvec2 dis_uv = UV * DissolveTiling + TIME * DissolveSpeed;",
    "\tvec4 dis = texture(DissolveTex, dis_uv);",
    "\tvec4 mixed = mix(main_tex, vec4(main_tex.xy * dis.xy, 0.0, 0.0), DissolveAmount);",
    "\tvec4 c = COLOR * mixed;",
    "\tALBEDO = c.rgb;",
    "\tALPHA = c.a;",
    "}",
  ].join("\n");

  var PORTADOS = {
    godot_scroll: { uniforms: CORPO_SCROLL, frag: FRAG_SCROLL },
    godot_dissolve: { uniforms: CORPO_DISSOLVE, frag: FRAG_DISSOLVE },
  };

  function opt(v, padrao) { return v === undefined ? padrao : v; }

  function gerarGdshader(mat) {
    var spec = PORTADOS[mat.shader];
    if (!spec) throw new Error("shader customizado não suportado na exportação nativa v1: " + mat.shader);
    var blend = BLEND[opt(mat.blend, "mix")];
    var cull = CULL[opt(mat.cull, "back")];
    var bb = opt(mat.billboard, "none");
    if (!blend) throw new Error("blend inválido no shader: " + mat.blend);
    if (!cull) throw new Error("cull inválido no shader: " + mat.cull);
    if (bb !== "none" && bb !== "particles") {
      throw new Error("billboard \"" + bb + "\" não suportado em ShaderMaterial (use none ou particles)");
    }
    var partes = [
      "shader_type spatial;",
      "render_mode " + blend + ", depth_draw_opaque, " + cull + ", unshaded;",
      "",
      spec.uniforms,
    ];
    if (bb === "particles") partes.push("", VERTEX_BILLBOARD);
    partes.push("", spec.frag, "");
    return partes.join("\n");
  }

  function gradiente2dSub(doc, g) {
    var offsets = [], cores = [];
    (g.gradient || []).forEach(function (p) {
      offsets.push(p[0]);
      var rgba = T.hexParaRgba(p[1]);
      cores.push(rgba[0], rgba[1], rgba[2], rgba[3]);
    });
    var gRef = doc.sub("Gradient", [
      "offsets = " + T.packedFloat(offsets),
      "colors = " + T.packedColor(cores),
    ]);
    var linhas = ["gradient = " + gRef];
    if (g.from) linhas.push("fill_from = " + T.vec2(g.from));
    if (g.to) linhas.push("fill_to = " + T.vec2(g.to));
    if (g.repeat !== undefined && g.repeat !== 0) linhas.push("repeat = " + T.inteiro(g.repeat));
    return doc.sub("GradientTexture2D", linhas);
  }

  function valorParametro(doc, val, caminhoRes) {
    if (typeof val === "number") return T.flut(val);
    if (typeof val === "string") return doc.ext("Texture2D", caminhoRes(val));
    if (Array.isArray(val) && val.length === 2) return T.vec2(val);
    if (Array.isArray(val) && val.length === 3) return T.vec3(val);
    if (val && typeof val === "object" && Array.isArray(val.gradient)) return gradiente2dSub(doc, val);
    throw new Error("valor de uniform não suportado na exportação: " + JSON.stringify(val));
  }

  function materialShaderSub(doc, mat, caminhoRes) {
    var codigo = gerarGdshader(mat);
    var shRef = doc.sub("Shader", ["code = " + T.texto(codigo)]);
    var linhas = [];
    if (mat.priority) linhas.push("render_priority = " + T.inteiro(mat.priority));
    linhas.push("shader = " + shRef);
    var u = mat.uniforms || {};
    Object.keys(u).sort().forEach(function (k) {
      if (u[k] === undefined || u[k] === null) return;
      linhas.push("shader_parameter/" + k + " = " + valorParametro(doc, u[k], caminhoRes));
    });
    return doc.sub("ShaderMaterial", linhas);
  }

  var SHADER_TRAIL = [
    "shader_type spatial;",
    "render_mode blend_mix, depth_draw_opaque, cull_disabled, unshaded, particle_trails;",
    "",
    "uniform sampler2D MainTex : hint_default_white;",
    "uniform vec2 Scroll = vec2(0.0, 0.0);",
    "uniform bool UseRedAsAlpha = false;",
    "uniform sampler2D ColorRamp : repeat_disable, hint_default_white;",
    "",
    "void fragment() {",
    "\tvec4 tex = texture(MainTex, vec2(UV.y, UV.x) - TIME * Scroll);",
    "\tvec3 tex_rgb = UseRedAsAlpha ? vec3(1.0) : tex.rgb;",
    "\tfloat tex_a = UseRedAsAlpha ? tex.r : tex.a;",
    "\tvec4 ramp = texture(ColorRamp, vec2(UV.y, 0.5));",
    "\tALBEDO = COLOR.rgb * ramp.rgb * tex_rgb;",
    "\tALPHA = COLOR.a * ramp.a * tex_a;",
    "}",
    "",
  ].join("\n");

  function gradiente1dSub(doc, paradas) {
    if (!Array.isArray(paradas) || paradas.length === 0) {
      throw new Error("color_ramp vazio na exportação");
    }
    var offsets = [], cores = [], hdr = false;
    paradas.forEach(function (p) {
      offsets.push(p[0]);
      var rgba = T.hexParaRgba(p[1]);
      if (Array.isArray(p[1])) hdr = true;
      cores.push(rgba[0], rgba[1], rgba[2], rgba[3]);
    });
    var gRef = doc.sub("Gradient", [
      "offsets = " + T.packedFloat(offsets),
      "colors = " + T.packedColor(cores),
    ]);
    var linhas = ["gradient = " + gRef];
    if (hdr) linhas.push("use_hdr = true");
    return doc.sub("GradientTexture1D", linhas);
  }

  function materialTrailSub(doc, c, caminhoRes) {
    var shRef = doc.sub("Shader", ["code = " + T.texto(SHADER_TRAIL)]);
    var linhas = [];
    if (c.priority) linhas.push("render_priority = " + T.inteiro(c.priority));
    linhas.push("shader = " + shRef);
    if (c.texture) linhas.push("shader_parameter/MainTex = " + doc.ext("Texture2D", caminhoRes(c.texture)));
    if (c.scroll) linhas.push("shader_parameter/Scroll = " + T.vec2(c.scroll));
    if (c.use_red_as_alpha === true) linhas.push("shader_parameter/UseRedAsAlpha = true");
    if (c.color_ramp) linhas.push("shader_parameter/ColorRamp = " + gradiente1dSub(doc, c.color_ramp));
    return doc.sub("ShaderMaterial", linhas);
  }

  return {
    gerarGdshader: gerarGdshader,
    materialShaderSub: materialShaderSub,
    materialTrailSub: materialTrailSub,
  };
})();

if (typeof module !== "undefined") module.exports = GodotExportShader;
