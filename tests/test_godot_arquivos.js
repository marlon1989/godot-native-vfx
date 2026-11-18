// Fase 6A/6C/6G: os arquivos reais de sprites/demo importados (AoE01, Projectile01, VFX_Sparks e os demais prefabs).
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const os = require("node:os");
const { spawnSync } = require("node:child_process");
const { serializar } = require("../web/efeito.js");
const { camada, efeito } = require("./godot_import_util.js");

// Arquivos reais de sprites/demo.

test("a curva de escala do Impact02 preserva o pico entre os passos da grade uniforme", () => {
  const p = camada(efeito("Prefabs/vfx_Projectile02_Impact.tscn"), "ImpactParticlesBright1");
  assert.ok(p.scale.curve.some(([t, v]) => Math.abs(t - 0.102439) < 0.001 && v === 1));
});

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

for (const nome of ["Projectile01", "Projectile02"]) {
  test(nome + ": BeamInside sem process_material tem gravidade zero", () => {
    const e = efeito("Prefabs/vfx_" + nome + ".tscn");
    assert.deepEqual(camada(e, "BeamInside").gravity, [0, 0, 0]);
  });
}

test("Projectile01: duas camadas trail3d com os valores do TrailBright; turbulência em alguma camada", () => {
  const e = efeito("Prefabs/vfx_Projectile01.tscn", "projetil");
  const t = camada(e, "TrailBright");
  assert.equal(t.type, "trail3d");
  assert.equal(t.length, 12);
  assert.equal(t.length_seconds, 0.16);
  assert.deepEqual(t.scroll, [2.5, 0]);
  assert.equal(t.use_red_as_alpha, true);
  assert.equal(t.billboard, true);
  assert.deepEqual(t.color_ramp, [[0, [6, 3, 1, 1]], [0.515695, [6, 3, 1, 0.242152]], [1, [6, 3, 1, 0]]]);
  assert.equal(camada(e, "TrailDark").type, "trail3d");
  assert.equal(t.priority, 0);
  assert.equal(camada(e, "TrailDark").priority, 0);
  assert.deepEqual(camada(e, "FloatingParticlesBright").turbulence,
    { strength: 1, scale: 0.1, speed: [0, 0, 0], speed_random: 0.5, influence: { min: 1, max: 1 } });
});

test("Projectile02: TrailBright preserva a mudança de cor HDR e o fade de alfa", () => {
  const e = efeito("Prefabs/vfx_Projectile02.tscn");
  const t = camada(e, "TrailBright");
  assert.equal(t.priority, 0);
  assert.equal(camada(e, "TrailDark").priority, 0);
  assert.deepEqual(t.color_ramp, [[0, [7, 7, 7, 1]], [0.300448, [0.8, 3.4, 7, 1]], [1, [0.8, 3.4, 7, 0]]]);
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
