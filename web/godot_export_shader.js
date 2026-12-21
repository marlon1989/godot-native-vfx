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

  var CORPO_ESCUDO = `varying float shield_phase;
uniform float GridScroll : hint_range(-4, 4, 1) = 0.0;
uniform float GridIntensity : hint_range(0, 1) = 0.0;
uniform float CellIntensity : hint_range(0, 2) = 0.0;
uniform float HitX : hint_range(-1, 1) = 0.0;
uniform float HitY : hint_range(-1, 1) = 0.0;
uniform float WaveWidth : hint_range(0, 0.06) = 0.0;
uniform float WaveSpeed : hint_range(0, 6, 1) = 0.0;
uniform float WaveIntensity : hint_range(0, 2) = 0.0;`;

  var FRAG_ESCUDO = `float shieldEdge(vec2 p)
{
    vec2 q = vec2(abs(p.x), p.y);
    float d = max((0.38*q.x - q.y - 0.88) / 1.069766, q.x - 0.72);
    d = max(d, (3.8*q.x + q.y - 2.72) / 3.929377);
    d = max(d, (1.55*q.x + q.y - 1.33) / 1.844587);
    return max(d, (0.68*q.x + q.y - 0.91) / 1.209297);
}

float shieldLine(float d, float width, float pixel)
{
    float w = sqrt(width*width + pixel*pixel*0.18);
    float x = d / w;
    return (width / w) * exp(-x*x);
}

vec2 hexOffset(vec2 p)
{
    vec2 tile = vec2(1.0, 1.7320508);
    vec2 a = mod(p + tile * 0.5, tile) - tile * 0.5;
    vec2 b = mod(p, tile) - tile * 0.5;
    return dot(a,a) < dot(b,b) ? a : b;
}

float hexDistance(vec2 delta)
{
    vec2 q = abs(delta);
    return max(q.x, dot(q, vec2(0.5, 0.8660254))) - 0.5;
}

float cellPulse(vec2 center, float phase)
{
    float delay = dot(center, vec2(0.37, 0.23)) + 0.14 * center.x * center.y;
    float blink = 0.5 + 0.5 * cos(6.2831853 * (phase * 2.0 + delay));
    vec2 hit = vec2(HitX, HitY) / 0.16 - center;
    float selectCell = 1.0 - smoothstep(-0.12, 0.0, hexDistance(hit));
    return max(selectCell, pow(clamp(blink, 0.0, 1.0), 12.0));
}

vec3 shieldGrid(vec2 p, float edge, float phase, float pixel)
{
    vec2 scroll = vec2(0.0, 1.7320508 * floor(clamp(GridScroll, -4.0, 4.0) + 0.5) * phase);
    vec2 grid = p / 0.16;
    vec2 delta = hexOffset(grid + scroll);
    float d = hexDistance(delta) * 0.16;
    float line = shieldLine(d, 0.0042, pixel);
    float radius = length(p + vec2(0.0, 0.07));
    float mask = smoothstep(0.067, 0.094, -edge) * smoothstep(0.17, 0.32, radius);
    float sweep = 0.5 + 0.5 * cos(6.2831853 * (radius - phase));
    float cells = clamp(CellIntensity, 0.0, 2.0) * cellPulse(grid - delta, phase);
    float fill = smoothstep(0.004, 0.026, -d);
    float net = clamp(GridIntensity, 0.0, 1.0) * (0.24 + 0.76 * sweep * sweep);
    return mask * (vec3(0.42, 0.94, 0.55) * line * net
         + vec3(0.26, 0.80, 0.45) * cells * (0.39 * shieldLine(d + 0.009, 0.004, pixel) + 0.25 * fill));
}

float shieldWaves(float edge, float phase, float pixel)
{
    float t = fract(phase * floor(clamp(WaveSpeed, 0.0, 6.0) + 0.5));
    float width = clamp(WaveWidth, 0.0, 0.06);
    float d = edge - 0.014 - 0.214 * t;
    float fade = smoothstep(0.0, 0.2, t) * (1.0 - smoothstep(0.26, 1.0, t));
    float line = shieldLine(d, width, pixel);
    float halo = shieldLine(d, min(0.068, width * 2.9), pixel);
    return clamp(WaveIntensity, 0.0, 2.0) * fade * (0.85 * line + 0.15 * halo);
}

vec4 shieldLight(vec2 uv, float phase)
{
    vec2 p = (uv - vec2(0.5)) * 2.64;
    float pixel = max(length(fwidth(p)) * 0.707107, 0.00001);
    float edge = shieldEdge(p);
    float rim = 0.78 * shieldLine(edge, 0.012, pixel) + 0.22 * shieldLine(edge, 0.042, pixel);
    rim += 0.42 * shieldLine(edge + 0.067, 0.007, pixel);
    float face = smoothstep(0.066, 0.09, -edge) * (0.017 + 0.052 * shieldLine(edge, 0.25, pixel));
    float wave = shieldWaves(edge, phase, pixel);
    vec3 light = vec3(rim + face) + vec3(0.31, 0.86, 0.82) * wave + shieldGrid(p, edge, phase, pixel);
    float coverage = min(1.0, max(max(light.r, light.g), light.b));
    return vec4(light / max(coverage, 0.00001), coverage);
}

void fragment()
{
    vec4 light = shieldLight(UV, shield_phase);
    ALBEDO = COLOR.rgb * light.rgb;
    ALPHA = COLOR.a * light.a;
}`;

  var CORPO_GELO = `varying float ice_phase;
uniform sampler2D IceTex : filter_linear_mipmap, repeat_disable;
uniform float BreakStart : hint_range(0, 1) = 0.0;
uniform float EdgeGlow : hint_range(0, 2) = 0.0;`;

  var FRAG_GELO = `vec4 iceFacet(vec2 uv, float phase)
{
    vec4 facet = texture(IceTex, uv);
    float onset = clamp(BreakStart, 0.0, 1.0);
    float t = max(phase - onset, 0.0) / max(1.0 - onset, 0.0001);
    float d = facet.a - mix(-0.12, 1.12, t);
    float coverage = smoothstep(-0.025, 0.025, d);
    float edge = 1.0 - smoothstep(0.01, 0.105, abs(d));
    float glint = 1.0 - smoothstep(0.0, 0.105, abs(uv.y + 2.7*phase - 1.16));
    vec3 light = vec3(0.48, 0.91, 1.0) * clamp(EdgeGlow, 0.0, 2.0);
    return vec4(facet.rgb + light * (edge + 0.24*glint), coverage);
}

void fragment()
{
    vec4 facet = iceFacet(UV, ice_phase);
    ALBEDO = COLOR.rgb * facet.rgb;
    ALPHA = COLOR.a * facet.a;
}`;

  var CORPO_MASCARA = `varying float mask_phase;
uniform sampler2D PhaseMask : filter_linear_mipmap, repeat_disable;
uniform float Turns : hint_range(-2, 2) = 0.0;
uniform float Reveal : hint_range(0, 1) = 0.0;`;

  var FRAG_MASCARA = `float phaseMaskAlpha(vec2 uv, float phase)
{
    float angle = 6.2831853 * clamp(Turns, -2.0, 2.0) * phase;
    float c = cos(angle), s = sin(angle);
    vec2 p = uv - vec2(0.5);
    vec2 q = vec2(c*p.x + s*p.y, c*p.y - s*p.x) + vec2(0.5);
    float alpha = texture(PhaseMask, clamp(q, vec2(0.0), vec2(1.0))).a;
    float t = min(phase / max(Reveal, 0.0001), 1.0);
    float head = mix(-0.06, 1.06, t);
    float visiblePart = 1.0 - smoothstep(head - 0.06, head + 0.06, q.x);
    return alpha * (Reveal > 0.0 ? visiblePart : 1.0);
}

void fragment()
{
    ALBEDO = COLOR.rgb;
    ALPHA = COLOR.a * phaseMaskAlpha(UV, mask_phase);
}`;

  function verticeComFase(nome) {
    return function (bb) {
      var base = bb === "particles" ? VERTEX_BILLBOARD : "void vertex() {\n}";
      return base.replace("void vertex() {", "void vertex() {\n\t" + nome + " = INSTANCE_CUSTOM.y;");
    };
  }

  var PORTADOS = {
    godot_ice: { uniforms: CORPO_GELO, frag: FRAG_GELO, vertex: verticeComFase("ice_phase") },
    godot_phase_mask: { uniforms: CORPO_MASCARA, frag: FRAG_MASCARA, vertex: verticeComFase("mask_phase") },
    godot_shield: { uniforms: CORPO_ESCUDO, frag: FRAG_ESCUDO, vertex: verticeComFase("shield_phase") },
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
    if (spec.vertex) partes.push("", spec.vertex(bb));
    else if (bb === "particles") partes.push("", VERTEX_BILLBOARD);
    partes.push("", spec.frag, "");
    return partes.join("\n");
  }

  function gradiente2dSub(doc, g) {
    var gRef = T.gradienteSub(doc, g.gradient || []);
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

  function validarTextura(u, textura, controles, nome) {
    if (typeof u[textura] !== "string" || !u[textura].endsWith(".png")) throw new Error(textura + " exige PNG");
    Object.keys(u).forEach(function (k) {
      if (k !== textura && (!controles.includes(k) || !Number.isFinite(u[k]))) {
        throw new Error("uniform de " + nome + " inválido: " + k);
      }
    });
  }

  function materialShaderSub(doc, mat, caminhoRes) {
    var codigo = gerarGdshader(mat);
    var shRef = doc.sub("Shader", ["code = " + T.texto(codigo)]);
    var linhas = [];
    if (mat.priority) linhas.push("render_priority = " + T.inteiro(mat.priority));
    linhas.push("shader = " + shRef);
    var u = mat.uniforms || {};
    if (mat.shader === "godot_phase_mask") validarTextura(u, "PhaseMask", ["Reveal", "Turns"], "máscara");
    if (mat.shader === "godot_ice") validarTextura(u, "IceTex", ["BreakStart", "EdgeGlow"], "gelo");
    Object.keys(u).sort().forEach(function (k) {
      if (u[k] === undefined || u[k] === null) return;
      if (mat.shader === "godot_shield" && (!CORPO_ESCUDO.includes("uniform float " + k + " :") || !Number.isFinite(u[k]))) {
        throw new Error("uniform de escudo inválido: " + k);
      }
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
    "\tALBEDO = ramp.rgb * tex_rgb;",
    "\tALPHA = ramp.a * tex_a;",
    "}",
    "",
  ].join("\n");

  function materialTrailSub(doc, c, caminhoRes) {
    var shRef = doc.sub("Shader", ["code = " + T.texto(SHADER_TRAIL)]);
    var linhas = [];
    if (c.priority) linhas.push("render_priority = " + T.inteiro(c.priority));
    linhas.push("shader = " + shRef);
    if (c.texture) linhas.push("shader_parameter/MainTex = " + doc.ext("Texture2D", caminhoRes(c.texture)));
    if (c.scroll) linhas.push("shader_parameter/Scroll = " + T.vec2(c.scroll));
    if (c.use_red_as_alpha === true) linhas.push("shader_parameter/UseRedAsAlpha = true");
    if (c.color_ramp) linhas.push("shader_parameter/ColorRamp = " + T.gradienteTextura1dSub(doc, c.color_ramp, true));
    return doc.sub("ShaderMaterial", linhas);
  }

  return {
    gerarGdshader: gerarGdshader,
    materialShaderSub: materialShaderSub,
    materialTrailSub: materialTrailSub,
  };
})();

if (typeof module !== "undefined") module.exports = GodotExportShader;
