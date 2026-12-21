var GodotExportTrail = (function () {
  var T = typeof module !== "undefined" ? require("./godot_export_tscn.js") : GodotExportTscn;
  var SH = typeof module !== "undefined" ? require("./godot_export_shader.js") : GodotExportShader;
  var FPS = 60;

  function opt(v, padrao) { return v === undefined ? padrao : v; }

  function duracaoTrilha(c) {
    return c.length_seconds !== undefined ? c.length_seconds : c.length / FPS;
  }

  var SHADER_PROCESSO_TRILHA = [
    "shader_type particles;",
    "render_mode disable_velocity;",
    "uniform bool FaceCamera;",
    "mat4 ribbon_basis(mat4 source) {",
    "\tif (FaceCamera) return source;",
    "\treturn mat4(source[1], -source[0], source[2], source[3]);",
    "}",
    "void start() {",
    "\tVELOCITY = -EMISSION_TRANSFORM[2].xyz;",
    "\tTRANSFORM = ribbon_basis(EMISSION_TRANSFORM);",
    "}",
    "void process() {",
    "\tvec3 step_dir = EMISSION_TRANSFORM[3].xyz - TRANSFORM[3].xyz;",
    "\tif (length(step_dir) > 0.00001) VELOCITY = normalize(step_dir);",
    "\tTRANSFORM = ribbon_basis(EMISSION_TRANSFORM);",
    "}",
    "",
  ].join("\n");

  function processoTrilhaSub(doc, billboard) {
    var shRef = doc.sub("Shader", ["code = " + T.texto(SHADER_PROCESSO_TRILHA)]);
    return doc.sub("ShaderMaterial", ["shader = " + shRef, "shader_parameter/FaceCamera = " + (billboard === true)]);
  }

  function malhaTrilhaSub(doc, c, duracao) {
    var bruto = c.length !== undefined ? Math.round(c.length) : Math.round(duracao * FPS);
    var secoes = Math.max(2, bruto);
    var linhas = [
      "shape = 0",
      "size = 2",
      "sections = " + T.inteiro(secoes),
      "section_length = " + T.num(duracao / secoes),
    ];
    if (c.curve) linhas.push("curve = " + T.curvaSub(doc, c.curve));
    return doc.sub("RibbonTrailMesh", linhas);
  }

  function addLinhasParticula(linhas, c, matRef, dados) {
    if (c.transform) linhas.push("transform = " + T.transform(c.transform));
    linhas.push("material_override = " + matRef);
    if ((c.start || 0) > 0) linhas.push("emitting = false");
    linhas.push("amount = " + T.inteiro(opt(c.amount, dados.amount)));
    linhas.push("lifetime = " + T.num(dados.duracao === undefined ? opt(c.life, FPS) / FPS : Math.max(dados.duracao, dados.vidaBase)));
  }

  function addTrilha(doc, c, seedRaiz, opcoes) {
    var duracao = Math.max(0.01, duracaoTrilha(c));
    var vidaBase = c.life > 0 ? c.life / FPS : 1;
    var matRef = SH.materialTrailSub(doc, c, function (rel) { return T.caminhoRes(rel, opcoes); });
    var pmRef = processoTrilhaSub(doc, c.billboard);
    var drawRef = malhaTrilhaSub(doc, c, duracao);
    var linhas = [];
    addLinhasParticula(linhas, c, matRef, { amount: 1, duracao: duracao, vidaBase: vidaBase });
    linhas.push("fixed_fps = " + FPS);
    linhas.push("local_coords = false");
    linhas.push("transform_align = " + (c.billboard === true ? 3 : 0));
    linhas.push("trail_enabled = true");
    linhas.push("trail_lifetime = " + T.num(duracao));
    linhas.push("metadata/vfx_trail = 1");
    doc.particulas3d(c, seedRaiz, linhas, { processo: pmRef, malha: drawRef });
  }

  return { addTrilha: addTrilha, addLinhasParticula: addLinhasParticula };
})();

if (typeof module !== "undefined") module.exports = GodotExportTrail;
