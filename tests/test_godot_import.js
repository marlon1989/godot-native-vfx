// Fase 6A: importador .tscn do Godot 4.4 -> objeto de efeito. Os arquivos são os reais de sprites/demo
// (sem pular: se faltarem, o teste falha). Os valores esperados foram conferidos à mão: as curvas
// seguem a Bézier de Curve::interpolate do Godot, e o transform é a ordem do Transform3D (base por linhas).
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const { importarTscn, classificarShader } = require("../web/godot_import.js");
const { serializar } = require("../web/efeito.js");
const { spawnSync } = require("node:child_process");
const os = require("node:os");

const DEMO = path.join(__dirname, "..", "sprites", "demo");
const ler = (rel) => fs.readFileSync(path.join(DEMO, rel), "utf8");
// Leitor de res://, como a página passa ao importador: o caminho relativo a sprites/demo.
const lerRes = (res) => ler(res.replace("res://", ""));
const efeito = (rel, id) => importarTscn(ler(rel), id || "teste", lerRes);
const PREFABS = [
  "Prefabs/AoE01.tscn", "Prefabs/AoE02.tscn", "Prefabs/vfx_Projectile01.tscn",
  "Prefabs/vfx_Projectile01_Impact.tscn", "Prefabs/vfx_Projectile01_Muzzle.tscn",
  "Prefabs/vfx_Projectile02.tscn", "Prefabs/vfx_Projectile02_Impact.tscn",
  "Prefabs/vfx_Projectile02_Muzzle.tscn", "Scenes/VFX_Sparks.tscn",
];
const camada = (e, nome) => {
  const c = e.layers.find((l) => l.name === nome);
  assert.ok(c, "camada " + nome + " existe");
  return c;
};

// Cenas sintéticas: só o necessário para cada regra.
const CENA = (...blocos) => "[gd_scene load_steps=2 format=3]\n\n" + blocos.join("");
const NO = (nome, tipo, pai, linhas) =>
  '[node name="' + nome + '" type="' + tipo + '"' + (pai === undefined ? "" : ' parent="' + pai + '"') +
  "]\n" + (linhas || []).join("\n") + "\n\n";
const SUB = (tipo, id, linhas) => '[sub_resource type="' + tipo + '" id="' + id + '"]\n' + (linhas || []).join("\n") + "\n\n";
const EXT = (tipo, id, caminho) => '[ext_resource type="' + tipo + '" path="' + caminho + '" id="' + id + '"]\n\n';
const RAIZ = NO("Raiz", "Node3D", undefined, []);

test("defaults do Godot 4.4 quando a chave falta", () => {
  const e = importarTscn(CENA(RAIZ, NO("P", "GPUParticles3D", ".", [])), "d");
  const p = camada(e, "P");
  assert.equal(p.type, "particles3d");
  assert.equal(p.start, 0);
  assert.equal(p.amount, 8);
  assert.equal(p.life, 60);
  assert.equal(p.life_random, 0);
  assert.equal(p.one_shot, false);
  assert.equal(p.explosiveness, 0);
  assert.equal(p.randomness, 0);
  assert.equal(p.local_coords, false);
  assert.deepEqual(p.transform, [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0]);
  assert.deepEqual(p.direction, [1, 0, 0]);
  assert.equal(p.spread, 45);
  assert.deepEqual(p.gravity, [0, -9.8, 0]);
  assert.deepEqual(p.speed, { min: 0, max: 0 });
  assert.deepEqual(p.radial_accel, { min: 0, max: 0 });
  assert.deepEqual(p.damping, { min: 0, max: 0 });
  assert.deepEqual(p.angle, { min: 0, max: 0 });
  assert.deepEqual(p.scale, { min: 1, max: 1 });
  assert.deepEqual(p.color, [1, 1, 1, 1]);
  assert.deepEqual(p.emission, { shape: "point" });
  assert.equal(p.turbulence, null);
  assert.equal(p.collision, null);
  assert.equal(p.align_y, false);
  assert.equal(p.draw, null);
  assert.deepEqual(p.material, { blend: "mix", billboard: "none", cull: "back", priority: 0 });
});

test("lifetime vira life em frames, delays do nó raiz viram start, lifetime_randomness vira life_random", () => {
  const e = importarTscn(CENA(
    NO("Raiz", "Node3D", undefined, ['delays = {&"P": 0.5}']),
    NO("P", "GPUParticles3D", ".", ["lifetime = 0.6", "lifetime_randomness = 0.25"])), "d");
  const p = camada(e, "P");
  assert.equal(p.start, 30);
  assert.equal(p.life, 36);
  assert.equal(p.life_random, 0.25);
});

test("transform: composto com o pai, e o nó raiz não entra", () => {
  const e = importarTscn(CENA(
    NO("Raiz", "Node3D", undefined, ["transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 5, 5, 5)"]),
    NO("Pai", "Node3D", ".", ["transform = Transform3D(2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 1, 0)"]),
    NO("P", "GPUParticles3D", "Pai", ["transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0)"])), "d");
  // base: 2 * I; origem: 2 * (0,1,0) + (0,1,0) = (0,3,0); a raiz (5,5,5) fica de fora.
  assert.deepEqual(camada(e, "P").transform, [2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 3, 0]);
});

test("emission: sphere com raio, sphere_surface, box com extents padrão (1,1,1)", () => {
  const e = importarTscn(CENA(
    SUB("ParticleProcessMaterial", "M1", ["emission_shape = 1", "emission_sphere_radius = 2.5"]),
    SUB("ParticleProcessMaterial", "M2", ["emission_shape = 3"]),
    SUB("ParticleProcessMaterial", "M3", ["emission_shape = 2", "emission_sphere_radius = 3.0"]),
    SUB("ParticleProcessMaterial", "M4", ["emission_shape = 1"]),
    RAIZ,
    NO("A", "GPUParticles3D", ".", ['process_material = SubResource("M1")']),
    NO("B", "GPUParticles3D", ".", ['process_material = SubResource("M2")']),
    NO("C", "GPUParticles3D", ".", ['process_material = SubResource("M3")']),
    NO("D", "GPUParticles3D", ".", ['process_material = SubResource("M4")'])), "d");
  assert.deepEqual(camada(e, "A").emission, { shape: "sphere", radius: 2.5 });
  assert.deepEqual(camada(e, "B").emission, { shape: "box", extents: [1, 1, 1] });
  assert.deepEqual(camada(e, "C").emission, { shape: "sphere_surface", radius: 3 });
  assert.deepEqual(camada(e, "D").emission, { shape: "sphere", radius: 1 });
});

test("turbulence: só com turbulence_enabled; padrões 1, 9, (0,0,0), 0.2, 0.1 e 0.1", () => {
  const e = importarTscn(CENA(
    SUB("ParticleProcessMaterial", "T1", ["turbulence_enabled = true"]),
    SUB("ParticleProcessMaterial", "T2", ["turbulence_enabled = true", "turbulence_noise_scale = 4",
      "turbulence_influence_min = 1.0"]),
    RAIZ,
    NO("A", "GPUParticles3D", ".", ['process_material = SubResource("T1")']),
    NO("B", "GPUParticles3D", ".", ['process_material = SubResource("T2")'])), "d");
  assert.deepEqual(camada(e, "A").turbulence,
    { strength: 1, scale: 9, speed: [0, 0, 0], speed_random: 0.2, influence: { min: 0.1, max: 0.1 } });
  assert.deepEqual(camada(e, "B").turbulence,
    { strength: 1, scale: 4, speed: [0, 0, 0], speed_random: 0.2, influence: { min: 1, max: 0.1 } });
});

test("collision: collision_mode >= 1 vira {bounce, friction}; align_y vem de particle_flag_align_y", () => {
  const e = importarTscn(CENA(
    SUB("ParticleProcessMaterial", "C1", ["collision_mode = 1", "collision_bounce = 0.3"]),
    SUB("ParticleProcessMaterial", "L1", ["particle_flag_align_y = true"]),
    RAIZ,
    NO("A", "GPUParticles3D", ".", ['process_material = SubResource("C1")']),
    NO("B", "GPUParticles3D", ".", ['process_material = SubResource("L1")'])), "d");
  assert.deepEqual(camada(e, "A").collision, { bounce: 0.3, friction: 0 });
  assert.equal(camada(e, "B").align_y, true);
});

test("material: blend, billboard, cull, priority e textura por caminho relativo a sprites", () => {
  const e = importarTscn(CENA(
    EXT("Texture2D", "1_a", "res://Textures/Beam01.png"),
    SUB("StandardMaterial3D", "S1", ["blend_mode = 2", "billboard_mode = 2", "cull_mode = 1",
      "render_priority = -1", 'albedo_texture = ExtResource("1_a")']),
    RAIZ,
    NO("P", "GPUParticles3D", ".", ['material_override = SubResource("S1")'])), "d");
  assert.deepEqual(camada(e, "P").material,
    { texture: "demo/Textures/Beam01.png", blend: "sub", billboard: "fixed_y", cull: "front", priority: -1 });
});

test("draw: QuadMesh com tamanho padrão [1,1]; ArrayMesh vira o caminho do .obj", () => {
  const e = importarTscn(CENA(
    EXT("ArrayMesh", "2_m", "res://Models/Ring.obj"),
    SUB("QuadMesh", "Q1", []),
    RAIZ,
    NO("A", "GPUParticles3D", ".", ['draw_pass_1 = SubResource("Q1")']),
    NO("B", "GPUParticles3D", ".", ['draw_pass_1 = ExtResource("2_m")'])), "d");
  assert.deepEqual(camada(e, "A").draw, { mesh: "quad", size: [1, 1] });
  assert.deepEqual(camada(e, "B").draw, { mesh: "demo/Models/Ring.obj" });
});

test("shader externo (.tres) é lido por ler e classificado; GradientTexture2D sem campos usa os padrões do Godot", () => {
  const e = importarTscn(CENA(
    EXT("Shader", "s", "res://Shaders/S_Shader01.tres"),
    SUB("GradientTexture2D", "G2", []),
    SUB("ShaderMaterial", "SM", ['shader = ExtResource("s")', 'shader_parameter/Mask = SubResource("G2")',
      "shader_parameter/Speed = Vector2(0, -2)"]),
    RAIZ,
    NO("P", "GPUParticles3D", ".", ['material_override = SubResource("SM")'])), "d", lerRes);
  // Sem MainTex na instância: o uniform de textura fica de fora (o runtime usa branco).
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

// [shader, blend, cull, billboard] de cada VisualShader dos prefabs e dos .tres da demo, pela chave do arquivo.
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
  // 6G: o Projectile01 agora traz o impacto composto, e o Fire dele (ShaderMaterial) entra no conjunto: 3 + 5 + 5 + 1 + 4.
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

test("trail3d: nó com script GPUTrail3D.gd; defaults length 100 e length_seconds = 100/60 arredondado", () => {
  const e = importarTscn(CENA(
    EXT("Script", "g", "res://GPUTrail-main/GPUTrail3D.gd"),
    RAIZ,
    NO("T", "GPUParticles3D", ".", ['script = ExtResource("g")'])), "d");
  const t = camada(e, "T");
  assert.equal(t.type, "trail3d");
  assert.equal(t.length, 100);
  assert.equal(t.length_seconds, 1.667);
  assert.deepEqual(t.scroll, [0, 0]);
  assert.equal(t.use_red_as_alpha, false);
  assert.equal(t.billboard, false);
});

test("duração: mínimo de 60 frames; seed 1; id recebido", () => {
  const e = importarTscn(CENA(RAIZ, NO("P", "GPUParticles3D", ".", ["lifetime = 0.1"])), "meu_id");
  assert.equal(e.id, "meu_id");
  assert.equal(e.seed, 1);
  assert.equal(camada(e, "P").life, 6);
  assert.equal(e.duration, 60);
  assert.equal(e.floor, undefined);
});

// Arquivos reais de sprites/demo.

test("AoE01: 11 camadas na ordem do arquivo; atrasos dos delays; duração pela camada mais longa", () => {
  const e = efeito("Prefabs/AoE01.tscn", "AoE01");
  assert.deepEqual(e.layers.map((l) => l.name), [
    "AnticipationParticles", "Cylinder", "CircleGround", "ImpactFlare", "ImpactParticles", "HalfSphere",
    "ShockwaveGround", "ShockwaveRings", "GroundMarkBright", "GroundMarkDark", "GroundBeamDark",
  ]);
  assert.equal(camada(e, "GroundBeamDark").start, 30);
  assert.equal(camada(e, "HalfSphere").start, 33);
  assert.equal(camada(e, "GroundBeamDark").life, 360);
  assert.equal(camada(e, "GroundMarkBright").life, 113, "1.89 s * 60 = 113.4, arredondado para 113");
  assert.equal(e.duration, 390);
  assert.equal(e.floor, undefined, "AoE01 não tem GPUParticlesCollisionBox3D");
});

test("AoE01 ImpactParticles: quantidade, vida, explosão, aleatoriedade, velocidade, quad e blend add", () => {
  const p = camada(efeito("Prefabs/AoE01.tscn"), "ImpactParticles");
  assert.equal(p.amount, 60);
  assert.equal(p.life, 36);
  assert.equal(p.explosiveness, 1);
  assert.equal(p.randomness, 1);
  assert.equal(p.spread, 180);
  assert.deepEqual(p.speed, { min: 5, max: 25 });
  assert.equal(p.align_y, true);
  assert.deepEqual(p.draw, { mesh: "quad", size: [0.8, 1.3] });
  assert.equal(p.material.blend, "add");
  assert.equal(p.material.cull, "disabled");
  assert.equal(p.material.texture, "demo/Textures/Beam01.png");
});

test("AoE01 Cylinder: mesh .obj, shader godot_scroll (S_Shader01) com Speed, MainTex e Mask (gradiente, from, to, repeat)", () => {
  const c = camada(efeito("Prefabs/AoE01.tscn"), "Cylinder");
  assert.deepEqual(c.draw, { mesh: "demo/Models/Cylinder.obj" });
  assert.equal(c.material.shader, "godot_scroll");
  assert.equal(c.material.uniforms.MainTex, "demo/Textures/Texture04.png");
  assert.deepEqual(c.material.uniforms.Speed, [0, -2]);
  assert.deepEqual(c.material.uniforms.Mask, {
    gradient: [[0, "#000000ff"], [1, "#ffffffff"]], from: [1, 0], to: [1, 1], repeat: 1,
  });
});

test("AoE01: transform com a base de -90 graus em X, emissão e textura por CompressedTexture2D", () => {
  const e = efeito("Prefabs/AoE01.tscn");
  assert.deepEqual(camada(e, "CircleGround").transform,
    [1, 0, 0, 0, -4.37114e-08, 1, 0, -1, -4.37114e-08, 0, -0.99, 0]);
  assert.equal(camada(e, "GroundMarkDark").material.texture, "demo/Textures/ImpactMark01.png");
  assert.deepEqual(camada(e, "AnticipationParticles").emission, { shape: "sphere_surface", radius: 3 });
});

test("curva Curve_ulx4j (AoE01): 16 amostras em k/15; t=0 -> 1; t=1 -> 0; meio a Bézier calculada à mão", () => {
  // Bézier de (0,1) a (1,0) com tangente direita -1.50605 no início: P1 = 1 - 1.50605/3 = 0.497983,
  // P2 = 0. Em u = 7/15: (1-u)^3 + 3(1-u)^2 u * 0.497983 = 0.350012, arredondado a 0.35.
  const a = camada(efeito("Prefabs/AoE01.tscn"), "AnticipationParticles").alpha_curve;
  assert.equal(a.length, 16);
  assert.deepEqual(a[0], [0, 1]);
  assert.deepEqual(a[7], [0.467, 0.35]);
  assert.deepEqual(a[15], [1, 0]);
});

// Fase 6C: ParticleProcessMaterial_3ldrp (AnticipationParticles) tem radial_accel_curve e damping_curve.
// Radial: Curve_hxiss, (0,10) -> (1,0) com tangentes 0: B(u) = 10(1-u)^2(1+2u); em u = 8/15, 4.50074 -> 4.501.
// Damping: Curve_t2tgn, (0,1) -> (1,100) com tangente esquerda 297.519 no fim: p2 = 100 - 297.519/3 = 0.827;
// em u = 8/15, 15.94977 -> 15.95.
test("AoE01 AnticipationParticles: radial_accel e damping trazem a curva (16 amostras)", () => {
  const p = camada(efeito("Prefabs/AoE01.tscn"), "AnticipationParticles");
  assert.equal(p.radial_accel.curve.length, 16);
  assert.deepEqual([p.radial_accel.min, p.radial_accel.max], [-13, -8]);
  assert.deepEqual(p.radial_accel.curve[0], [0, 10]);
  assert.deepEqual(p.radial_accel.curve[8], [0.533, 4.501]);
  assert.deepEqual(p.radial_accel.curve[15], [1, 0]);
  assert.deepEqual([p.damping.min, p.damping.max], [3, 3]);
  assert.deepEqual(p.damping.curve[0], [0, 1]);
  assert.deepEqual(p.damping.curve[8], [0.533, 15.95]);
  assert.deepEqual(p.damping.curve[15], [1, 100]);
});

test("curva de 3 pontos com limites 0-5 (Curve_in5cj): antes do primeiro ponto vale 5", () => {
  const xyz = camada(efeito("Prefabs/AoE01.tscn"), "ImpactParticles").scale.curve_xyz;
  assert.equal(xyz.length, 3);
  assert.deepEqual(xyz[1][0], [0, 5]);
  assert.deepEqual(xyz[1][15], [1, 0]);
  assert.deepEqual(xyz[0][0], [0, 1]);
  assert.deepEqual(xyz[2][15], [1, 1]);
});

test("gradiente com offsets (Gradient_in5cj) arredonda t a 3 casas e converte cor para #rrggbbaa", () => {
  const rampa = camada(efeito("Prefabs/AoE01.tscn"), "HalfSphere").color_ramp;
  assert.deepEqual(rampa, [[0.112, "#ffffffff"], [0.296, "#999999ff"], [1, "#000000ff"]]);
});

test("gradiente só com colors (Gradient_2cfjd) espalha as paradas em 0 e 1", () => {
  const rampa = camada(efeito("Prefabs/AoE01.tscn"), "ShockwaveGround").color_ramp;
  assert.deepEqual(rampa, [[0, "#ffffffff"], [1, "#000000ff"]]);
});

test("Projectile01: duas camadas trail3d com os valores do TrailBright; turbulência em alguma camada", () => {
  const e = efeito("Prefabs/vfx_Projectile01.tscn", "projetil");
  const t = camada(e, "TrailBright");
  assert.equal(t.type, "trail3d");
  assert.equal(t.length, 12);
  assert.equal(t.length_seconds, 0.16);
  assert.deepEqual(t.scroll, [2.5, 0]);
  assert.equal(t.use_red_as_alpha, true);
  assert.equal(t.billboard, true);
  assert.equal(camada(e, "TrailDark").type, "trail3d");
  assert.deepEqual(camada(e, "FloatingParticlesBright").turbulence,
    { strength: 1, scale: 0.1, speed: [0, 0, 0], speed_random: 0.5, influence: { min: 1, max: 1 } });
});

test("VFX_Sparks: transforms compostos com o pai, colisão e chão em -0.9 (caixa padrão 2x2x2 sob Ground)", () => {
  const e = efeito("Scenes/VFX_Sparks.tscn", "faiscas");
  const s = e.layers.filter((l) => l.type === "particles3d");
  assert.equal(s.length, 2);
  assert.deepEqual(s[0].transform, [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, -0.699155, 0]);
  assert.deepEqual(s[1].transform, [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, -0.625947, -4]);
  assert.deepEqual(s[0].collision, { bounce: 0.3, friction: 0 });
  assert.deepEqual(s[1].collision, { bounce: 0.3, friction: 0 });
  // Ground em y=-1; caixa de escala y 0.1 e tamanho 2: topo = -1 + 0.1 * 2 / 2.
  assert.equal(e.floor, -0.9);
  assert.equal(e.duration, 60);
});

// A saída do importador, no texto que a página salva, passa no parser C real (VFX_PARSE_CHECK, como test_web.js).
test("saída do importador passa no parser C real: 8 prefabs e VFX_Sparks", () => {
  const bin = process.env.VFX_PARSE_CHECK;
  assert.ok(bin, "defina VFX_PARSE_CHECK com o executável parse_check (o ctest faz isso)");
  const arquivos = [
    "Prefabs/AoE01.tscn", "Prefabs/AoE02.tscn", "Prefabs/vfx_Projectile01.tscn",
    "Prefabs/vfx_Projectile01_Impact.tscn", "Prefabs/vfx_Projectile01_Muzzle.tscn",
    "Prefabs/vfx_Projectile02.tscn", "Prefabs/vfx_Projectile02_Impact.tscn",
    "Prefabs/vfx_Projectile02_Muzzle.tscn", "Scenes/VFX_Sparks.tscn",
  ];
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), "vfx-godot-"));
  try {
    for (const rel of arquivos) {
      const id = path.basename(rel, ".tscn").toLowerCase();
      const arquivo = path.join(dir, id + ".json");
      fs.writeFileSync(arquivo, serializar(efeito(rel, id)) + "\n");
      const r = spawnSync(bin, [arquivo], { encoding: "utf8" });
      assert.equal(r.error, undefined, rel);
      assert.equal(r.status, 0, rel + ": " + r.stdout);
    }
  } finally {
    fs.rmSync(dir, { recursive: true, force: true });
  }
});

test("Projectile01 e demais prefabs: importam sem exceção; curvas e gradientes com até 16 paradas e t crescente em [0,1]", () => {
  const arquivos = [
    "Prefabs/AoE01.tscn", "Prefabs/AoE02.tscn", "Prefabs/vfx_Projectile01.tscn",
    "Prefabs/vfx_Projectile01_Impact.tscn", "Prefabs/vfx_Projectile01_Muzzle.tscn",
    "Prefabs/vfx_Projectile02.tscn", "Prefabs/vfx_Projectile02_Impact.tscn",
    "Prefabs/vfx_Projectile02_Muzzle.tscn", "Scenes/VFX_Sparks.tscn",
  ];
  const paradas = (v, acc) => {
    if (Array.isArray(v) && v.length && v.every((p) => Array.isArray(p) && p.length === 2 && typeof p[0] === "number")) {
      acc.push(v);
    } else if (Array.isArray(v)) {
      v.forEach((x) => paradas(x, acc));
    } else if (v && typeof v === "object") {
      Object.values(v).forEach((x) => paradas(x, acc));
    }
    return acc;
  };
  for (const rel of arquivos) {
    const e = efeito(rel);
    assert.ok(e.layers.length > 0, rel + " tem camadas");
    for (const lista of paradas(e.layers, [])) {
      assert.ok(lista.length <= 16, rel + ": até 16 paradas");
      lista.forEach((p, i) => {
        assert.ok(p[0] >= 0 && p[0] <= 1, rel + ": t em [0,1]");
        if (i > 0) assert.ok(p[0] > lista[i - 1][0], rel + ": t estritamente crescente");
      });
    }
  }
});
