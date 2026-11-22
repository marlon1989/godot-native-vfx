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

  return { gerarGdshader: gerarGdshader, materialShaderSub: materialShaderSub };
})();

if (typeof module !== "undefined") module.exports = GodotExportShader;
