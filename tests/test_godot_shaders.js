const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const { importarTscn, classificarShader } = require("../web/godot_import.js");
const { CENA, NO, SUB, EXT, RAIZ, camada, efeito, lerRes, ler, PREFABS } = require("./godot_import_util.js");

test("shader externo (.tres) é lido por ler e classificado; GradientTexture2D sem campos usa os padrões do Godot", () => {
  const e = importarTscn(CENA(
    EXT("Shader", "s", "res://Shaders/S_Shader01.tres"),
    SUB("GradientTexture2D", "G2", []),
    SUB("ShaderMaterial", "SM", ['shader = ExtResource("s")', 'shader_parameter/Mask = SubResource("G2")',
      "shader_parameter/Speed = Vector2(0, -2)"]),
    RAIZ,
    NO("P", "GPUParticles3D", ".", ['material_override = SubResource("SM")'])), "d", lerRes);
  assert.deepEqual(camada(e, "P").material, {
    shader: "godot_scroll",
    blend: "add",
    cull: "disabled",
    billboard: "none",
    priority: 0,
    uniforms: {
      Mask: { gradient: [[0, "#000000ff"], [1, "#ffffffff"]], from: [0, 0], to: [1, 0], repeat: 0 },
      Speed: [0, -2],
    },
  });
});

test("6D: uniform padrão do código preenche o que a instância não define (DissolveTiling [1,1]); a instância vence", () => {
  const e = importarTscn(CENA(
    EXT("Shader", "s", "res://Shaders/S_Fire.tres"),
    EXT("Texture2D", "1_a", "res://Textures/Beam01.png"),
    SUB("ShaderMaterial", "SM", ['shader = ExtResource("s")', 'shader_parameter/MainTex = ExtResource("1_a")',
      "shader_parameter/DissolveAmount = 0.5"]),
    RAIZ,
    NO("P", "GPUParticles3D", ".", ['material_override = SubResource("SM")'])), "d", lerRes);
  assert.deepEqual(camada(e, "P").material, {
    shader: "godot_dissolve",
    blend: "add",
    cull: "back",
    billboard: "particles",
    priority: 0,
    uniforms: {
      MainTex: "demo/Textures/Beam01.png",
      DissolveTiling: [1, 1],
      DissolveSpeed: [0, 0],
      DissolveAmount: 0.5,
    },
  });
});

test("6D: uniforms que não são de nenhum shader portado são erro com o nome do shader", () => {
  const codigo = 'code = "shader_type spatial;\\nrender_mode blend_add;\\nuniform vec2 Speed;\\nuniform sampler2D MainTex;"';
  assert.throws(() => importarTscn(CENA(
    SUB("VisualShader", "VS", [codigo]),
    SUB("ShaderMaterial", "SM", ['shader = SubResource("VS")']),
    RAIZ,
    NO("P", "GPUParticles3D", ".", ['material_override = SubResource("SM")'])), "d"), /shader VS/);
});

test("6D: shader externo sem ler é erro com o nome do arquivo", () => {
  assert.throws(() => importarTscn(CENA(
    EXT("Shader", "s", "res://Shaders/S_Test.tres"),
    SUB("ShaderMaterial", "SM", ['shader = ExtResource("s")']),
    RAIZ,
    NO("P", "GPUParticles3D", ".", ['material_override = SubResource("SM")'])), "d"), /S_Test/);
});

function classificarDemo() {
  const INLINE = /\[sub_resource type="VisualShader" id="([^"]+)"\]\ncode = "([\s\S]*?)"\n/g;
  const achados = {};
  for (const rel of PREFABS) {
    for (const m of ler(rel).matchAll(INLINE)) {
      achados[path.basename(rel) + " " + m[1]] = classificarShader(m[2], m[1]);
    }
  }
  for (const rel of ["Shaders/S_Shader01.tres", "Shaders/S_Shader01ALT.tres", "Shaders/S_Fire.tres"]) {
    achados[rel] = classificarShader(/^\[resource\]\ncode = "([\s\S]*?)"\n/m.exec(ler(rel))[1], rel);
  }
  return Object.fromEntries(Object.entries(achados).map(([k, v]) => [k, [v.shader, v.blend, v.cull, v.billboard]]));
}

test("6D: classificação das 13 VisualShaders da demo (shader, blend, cull, billboard)", () => {
  assert.deepEqual(classificarDemo(), {
    "AoE02.tscn VisualShader_6khyn": ["godot_scroll", "add", "disabled", "none"],
    "AoE02.tscn VisualShader_6i4xr": ["godot_dissolve", "mix", "back", "particles"],
    "vfx_Projectile01.tscn VisualShader_25dc1": ["godot_scroll", "mix", "disabled", "none"],
    "vfx_Projectile01.tscn VisualShader_t4idc": ["godot_scroll", "add", "disabled", "none"],
    "vfx_Projectile01.tscn VisualShader_6i4xr": ["godot_dissolve", "mix", "back", "particles"],
    "vfx_Projectile01_Impact.tscn VisualShader_b0ixi": ["godot_dissolve", "add", "back", "particles"],
    "vfx_Projectile02.tscn VisualShader_1hcqy": ["godot_scroll", "add", "disabled", "none"],
    "vfx_Projectile02.tscn VisualShader_7mmxw": ["godot_scroll", "mix", "disabled", "none"],
    "vfx_Projectile02.tscn VisualShader_t4idc": ["godot_scroll", "add", "disabled", "none"],
    "vfx_Projectile02.tscn VisualShader_6i4xr": ["godot_dissolve", "mix", "back", "particles"],
    "Shaders/S_Shader01.tres": ["godot_scroll", "add", "disabled", "none"],
    "Shaders/S_Shader01ALT.tres": ["godot_scroll", "add", "disabled", "particles"],
    "Shaders/S_Fire.tres": ["godot_dissolve", "add", "back", "particles"],
  });
});

test("6D: materiais de shader dos prefabs (HalfSphere de AoE02, Fire, ShockwaveRings, CapsuleDark)", () => {
  const halfSphere = camada(efeito("Prefabs/AoE02.tscn"), "HalfSphere").material;
  assert.equal(halfSphere.shader, "godot_scroll");
  assert.deepEqual([halfSphere.blend, halfSphere.cull, halfSphere.billboard], ["add", "disabled", "none"]);
  assert.deepEqual(halfSphere.uniforms.Speed, [0.5, 0.8]);
  const fogo = camada(efeito("Prefabs/AoE02.tscn"), "Fire").material;
  assert.equal(fogo.shader, "godot_dissolve");
  assert.deepEqual([fogo.blend, fogo.cull, fogo.billboard], ["add", "back", "particles"]);
  assert.equal(fogo.uniforms.DissolveAmount, 0.9);
  assert.deepEqual(fogo.uniforms.DissolveSpeed, [0, 0.7]);
  assert.deepEqual(fogo.uniforms.DissolveTiling, [1, 1]);
  assert.equal(fogo.uniforms.DissolveTex, "demo/Textures/Texture02.png");
  const anel = camada(efeito("Prefabs/AoE01.tscn"), "ShockwaveRings").material;
  assert.deepEqual([anel.shader, anel.blend, anel.cull, anel.billboard], ["godot_scroll", "add", "disabled", "particles"]);
  assert.deepEqual(anel.uniforms.Speed, [0, 1.5]);
  const capsula = camada(efeito("Prefabs/vfx_Projectile01.tscn"), "CapsuleDark").material;
  assert.deepEqual([capsula.shader, capsula.blend, capsula.cull], ["godot_scroll", "mix", "disabled"]);
  assert.deepEqual(capsula.uniforms.Speed, [0, -1.5]);
});

test("6D: todo material de shader da demo traz as texturas do seu shader (nenhum uniform de textura cai fora)", () => {
  const SAMPLERS = { godot_scroll: ["MainTex", "Mask"], godot_dissolve: ["MainTex", "DissolveTex"] };
  let usados = 0;
  for (const rel of PREFABS) {
    for (const c of efeito(rel).layers) {
      const m = c.material;
      if (!m || !m.shader) continue;
      usados++;
      for (const nome of SAMPLERS[m.shader]) assert.ok(m.uniforms[nome], rel + " " + c.name + ": " + nome);
    }
  }
  assert.equal(usados, 18, "18 GPUParticles3D com ShaderMaterial nos prefabs (3 + 5 + 5 + 1 + 4)");
});

test("6D: render_priority do ShaderMaterial vira material.priority (CapsuleBright 2, CapsuleDark 1, CapsuleSmall 3, Smoke -1; AoE02 Smoke -1)", () => {
  const proj = efeito("Prefabs/vfx_Projectile01.tscn");
  assert.equal(camada(proj, "CapsuleBright").material.priority, 2);
  assert.equal(camada(proj, "CapsuleDark").material.priority, 1);
  assert.equal(camada(proj, "CapsuleSmall").material.priority, 3);
  assert.equal(camada(proj, "Smoke").material.priority, -1);
  assert.equal(camada(efeito("Prefabs/AoE02.tscn"), "Smoke").material.priority, -1);
});

test("6D: os shaders que os prefabs referenciam são os portados e existem em shaders/", () => {
  const nomes = new Set();
  for (const rel of PREFABS) {
    for (const c of efeito(rel).layers) if (c.material && c.material.shader) nomes.add(c.material.shader);
  }
  assert.deepEqual([...nomes].sort(), ["godot_dissolve", "godot_scroll"]);
  for (const n of nomes) assert.ok(fs.existsSync(path.join(__dirname, "..", "shaders", n + ".fs")), "shaders/" + n + ".fs");
});

test("escudo compartilha a função de luz com GLSL e reinicia pela idade da partícula", () => {
  const { gerarGdshader } = require("../web/godot_export_shader.js");
  const shader = gerarGdshader({ shader: "godot_shield", billboard: "particles" });
  const glsl = fs.readFileSync(path.join(__dirname, "../shaders/godot_shield.fs"), "utf8");
  const corpo = glsl.slice(glsl.indexOf("float shieldEdge"), glsl.indexOf("void main")).trim();
  assert.ok(corpo.length > 0 && shader.replace(/\r/g, "").includes(corpo.replace(/\r/g, "")));
  assert.match(shader, /shield_phase = INSTANCE_CUSTOM\.y/);
  assert.doesNotMatch(shader, /\bTIME\b/);
  assert.throws(() => classificarShader(shader.replaceAll("shieldLight", "other"), "other"), /incompatível/);
});

test("escudo exporta parâmetros omitidos com valor zero e rejeita vetores", () => {
  const { exportarTscn } = require("../web/godot_export.js");
  const e = structuredClone(require("../vfx/escudo_energia_3d.json"));
  const m = e.layers[0].material;
  m.uniforms = { WaveWidth: 0.005 };
  const u = importarTscn(exportarTscn(e), e.id).layers.find(c => c.name === "Brasao").material.uniforms;
  assert.equal(u.WaveWidth, 0.005);
  assert.equal(u.CellIntensity, 0);
  m.uniforms.HitY = [1, 2];
  assert.throws(() => exportarTscn(e), /uniform de escudo inválido/);
});
