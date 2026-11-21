const test = require("node:test");
const assert = require("node:assert/strict");
const { importarTscn, indexarImports } = require("../web/godot_import.js");
const { CENA, NO, SUB, EXT, RAIZ, camada } = require("./godot_import_util.js");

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

test("gravidade é zero sem process_material", () => {
  const e = importarTscn(CENA(RAIZ, NO("P", "GPUParticles3D", ".", [])), "d");
  assert.deepEqual(camada(e, "P").gravity, [0, 0, 0]);
});

test("gravidade padrão é mantida com ParticleProcessMaterial vazio", () => {
  const e = importarTscn(CENA(
    SUB("ParticleProcessMaterial", "M", []),
    RAIZ,
    NO("P", "GPUParticles3D", ".", ['process_material = SubResource("M")'])), "d");
  assert.deepEqual(camada(e, "P").gravity, [0, -9.8, 0]);
});

test("lifetime vira life em frames, delays do nó raiz viram start, lifetime_randomness do material vira life_random", () => {
  const e = importarTscn(CENA(
    SUB("ParticleProcessMaterial", "M", ["lifetime_randomness = 0.25"]),
    NO("Raiz", "Node3D", undefined, ['delays = {&"P": 0.5}']),
    NO("P", "GPUParticles3D", ".", ["lifetime = 0.6", 'process_material = SubResource("M")'])), "d");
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
  assert.deepEqual(camada(e, "P").transform, [2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 3, 0]);
});

test("emission: sphere com raio, sphere_surface, box com extents padrão (1,1,1) e scale", () => {
  const e = importarTscn(CENA(
    SUB("ParticleProcessMaterial", "M1", ["emission_shape = 1", "emission_sphere_radius = 2.5"]),
    SUB("ParticleProcessMaterial", "M2", ["emission_shape = 3"]),
    SUB("ParticleProcessMaterial", "M3", ["emission_shape = 2", "emission_sphere_radius = 3.0"]),
    SUB("ParticleProcessMaterial", "M4", ["emission_shape = 1"]),
    SUB("ParticleProcessMaterial", "M5", ["emission_shape = 1", "emission_sphere_radius = 1.5", "emission_shape_scale = Vector3(1, 0, 1)"]),
    RAIZ,
    NO("A", "GPUParticles3D", ".", ['process_material = SubResource("M1")']),
    NO("B", "GPUParticles3D", ".", ['process_material = SubResource("M2")']),
    NO("C", "GPUParticles3D", ".", ['process_material = SubResource("M3")']),
    NO("D", "GPUParticles3D", ".", ['process_material = SubResource("M4")']),
    NO("E", "GPUParticles3D", ".", ['process_material = SubResource("M5")'])), "d");
  assert.deepEqual(camada(e, "A").emission, { shape: "sphere", radius: 2.5 });
  assert.deepEqual(camada(e, "B").emission, { shape: "box", extents: [1, 1, 1] });
  assert.deepEqual(camada(e, "C").emission, { shape: "sphere_surface", radius: 3 });
  assert.deepEqual(camada(e, "D").emission, { shape: "sphere", radius: 1 });
  assert.deepEqual(camada(e, "E").emission, { shape: "sphere", radius: 1.5, scale: [1, 0, 1] });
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
  assert.equal(t.priority, 0);
  assert.equal(t.use_red_as_alpha, false);
  assert.equal(t.billboard, false);
});

test("trail3d usa a prioridade do material_override ou do material da malha", () => {
  const trilha = ['script = ExtResource("g")', 'draw_pass_1 = SubResource("Q")'];
  const e = importarTscn(CENA(
    EXT("Script", "g", "res://GPUTrail-main/GPUTrail3D.gd"),
    SUB("ShaderMaterial", "A", ["render_priority = -2"]),
    SUB("StandardMaterial3D", "B", ["render_priority = 3"]),
    SUB("QuadMesh", "Q", ['material = SubResource("B")']), RAIZ,
    NO("Override", "GPUParticles3D", ".", [...trilha, 'material_override = SubResource("A")']),
    NO("Malha", "GPUParticles3D", ".", trilha)), "d");
  assert.equal(camada(e, "Override").priority, -2);
  assert.equal(camada(e, "Malha").priority, 3);
});

test("use_hdr preserva floats só na rampa de trail3d", () => {
  for (const hdr of [false, true]) {
    const offsets = hdr ? "0.5001, 0.5002" : "0.123456, 0.987654";
    const e = importarTscn(CENA(
      EXT("Script", "g", "res://GPUTrail-main/GPUTrail3D.gd"),
      SUB("Gradient", "G", ["offsets = PackedFloat32Array(" + offsets + ")",
        "colors = PackedColorArray(2, 0.5, 0.25, 1, 0, 3, 0, 0.5)"]),
      SUB("GradientTexture1D", "T", ['gradient = SubResource("G")', "use_hdr = " + hdr]),
      SUB("ParticleProcessMaterial", "M", ['color_ramp = SubResource("T")']), RAIZ,
      NO("Trilha", "GPUParticles3D", ".", ['script = ExtResource("g")', 'color_ramp = SubResource("T")']),
      NO("P", "GPUParticles3D", ".", ['process_material = SubResource("M")'])), "d");
    const hex = [[0.123, "#ff8040ff"], [0.988, "#00ff0080"]];
    assert.deepEqual(camada(e, "P").color_ramp.map((p) => p[1]), ["#ff8040ff", "#00ff0080"]);
    const floats = [[0.5001, [2, 0.5, 0.25, 1]], [0.5002, [0, 3, 0, 0.5]]];
    assert.deepEqual(camada(e, "Trilha").color_ramp, hdr ? floats : hex);
  }
});

test("duração: mínimo de 60 frames; seed 1; id recebido", () => {
  const e = importarTscn(CENA(RAIZ, NO("P", "GPUParticles3D", ".", ["lifetime = 0.1"])), "meu_id");
  assert.equal(e.id, "meu_id");
  assert.equal(e.seed, 1);
  assert.equal(camada(e, "P").life, 6);
  assert.equal(e.duration, 60);
  assert.equal(e.floor, undefined);
});

test("DESC-020: turbulence_initial_displacement não nulo falha quando turbulence está ativa", () => {
  const cena = (extra) => CENA(SUB("ParticleProcessMaterial", "T", extra),
    RAIZ, NO("P", "GPUParticles3D", ".", ['process_material = SubResource("T")']));
  assert.throws(() => importarTscn(cena(["turbulence_enabled = true",
    "turbulence_initial_displacement_min = 0.5"]), "d"), /turbulence_initial_displacement/);
  assert.throws(() => importarTscn(cena(["turbulence_enabled = true",
    "turbulence_initial_displacement_max = -0.2"]), "d"), /turbulence_initial_displacement/);
  const zero = importarTscn(cena(["turbulence_enabled = true",
    "turbulence_initial_displacement_min = 0", "turbulence_initial_displacement_max = 0"]), "d");
  assert.equal(camada(zero, "P").turbulence.strength, 1);
  const off = importarTscn(cena(["turbulence_initial_displacement_min = 2.0"]), "d");
  assert.equal(camada(off, "P").turbulence, null);
});

test("DESC-014: indexarImports resolve subpastas e falha sem entrada quando mapa é passado", () => {
  const imp = '[remap]\ntype="CompressedTexture2D"\n[deps]\nsource_file="res://FX/Sub/Raio.png"\n' +
    'dest_files=["res://.godot/imported/Raio.png-0123456789abcdef0123456789abcdef.s3tc.ctex"]\n';
  const load = (path) => CENA(
    SUB("CompressedTexture2D", "X", ['load_path = "' + path + '"']),
    SUB("StandardMaterial3D", "M", ['albedo_texture = SubResource("X")']),
    RAIZ, NO("P", "GPUParticles3D", ".", ['material_override = SubResource("M")']));
  const ler = () => "";
  ler.importados = indexarImports([imp]);
  const raio = "res://.godot/imported/Raio.png-0123456789abcdef0123456789abcdef.s3tc.ctex";
  const falta = "res://.godot/imported/Fantasma.png-0123456789abcdef0123456789abcdef.s3tc.ctex";
  assert.equal(camada(importarTscn(load(raio), "d", ler), "P").material.texture, "demo/FX/Sub/Raio.png");
  assert.throws(() => importarTscn(load(falta), "d", ler), /sem \.import/);
  assert.equal(camada(importarTscn(load(raio), "d"), "P").material.texture, "demo/Textures/Raio.png");
});
