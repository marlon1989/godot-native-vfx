const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const GodotExport = require("../web/godot_export.js");
const GodotExportZip = require("../web/godot_export_zip.js");
const GodotImport = require("../web/godot_import.js");
const GodotTscn = require("../web/godot_tscn.js");
const { harness } = require("./vm_harness.js");

function perto(a, b, tol) {
  assert.ok(Math.abs(a - b) <= (tol || 1e-3), "esperado " + a + " ~ " + b);
}

function vetorPerto(a, b, tol) {
  assert.equal(a.length, b.length);
  for (let i = 0; i < a.length; i++) perto(a[i], b[i], tol);
}

const CAMADA_ESTRELAS = {
  type: "particles3d",
  name: "Estrelas",
  start: 0,
  transform: [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 2, 0],
  amount: 48,
  life: 60,
  life_random: 0.25,
  one_shot: true,
  explosiveness: 0.95,
  randomness: 0.3,
  local_coords: false,
  align_y: true,
  emission: { shape: "sphere", radius: 0.2, scale: [1, 1.5, 1] },
  direction: [0, 1, 0],
  spread: 180,
  gravity: [0, -4.5, 0],
  speed: { min: 2.0, max: 5.0 },
  radial_accel: { min: 0, max: 3, curve: [[0, 0], [0.5, 4.5], [1, 0]] },
  damping: { min: 1, max: 2, curve: [[0, 1], [1, 10]] },
  angle: { min: -45, max: 45 },
  scale: { min: 0.3, max: 0.8, curve: [[0, 0.2], [0.4, 1], [1, 0]] },
  color: [4.0, 2.2, 0.8, 1],
  color_ramp: [[0, "#ffffffff"], [0.5, "#ffaa33ff"], [1, "#ff220000"]],
  alpha_curve: [[0, 1], [0.7, 0.8], [1, 0]],
  turbulence: {
    strength: 1.5,
    scale: 6,
    speed: [0.5, 1, 0],
    speed_random: 0.2,
    influence: { min: 0.1, max: 0.4 },
  },
  collision: { bounce: 0.5, friction: 0.2 },
  draw: { mesh: "quad", size: [0.25, 0.5] },
  material: {
    blend: "add",
    billboard: "particles",
    cull: "disabled",
    priority: 2,
    texture: "demo/Textures/Circle02.png",
    vertex_srgb: true,
  },
};

const CAMADA_ANEL = {
  type: "particles3d",
  name: "Anel",
  start: 0,
  amount: 1,
  life: 30,
  one_shot: true,
  emission: { shape: "box", extents: [0.5, 0.1, 0.5] },
  direction: [0, 1, 0],
  spread: 0,
  gravity: [0, 0, 0],
  speed: 0,
  scale: {
    min: 1,
    max: 1,
    curve_xyz: [
      [[0, 0.2], [1, 2.0]],
      [[0, 1.0], [1, 0.5]],
      [[0, 0.2], [1, 2.0]],
    ],
  },
  color: [1.5, 3.0, 4.0, 1],
  draw: { mesh: "demo/Models/Ring.obj" },
  material: {
    blend: "add",
    billboard: "none",
    cull: "back",
    texture: "demo/Textures/Circle02.png",
  },
};

function efeitoCompleto() {
  return {
    id: "teste_export",
    duration: 90,
    seed: 100007,
    color_space: "linear",
    floor: -0.9,
    camera: { position: [0, 3, 8], target: [0, 1, 0], fov: 60 },
    glow: {
      enabled: true,
      threshold: 0.5,
      scale: 1.5,
      intensity: 0.25,
      levels: [0, 0.4, 0.2, 0.1, 0, 0.13, 0.25],
      blend: 0,
    },
    layers: [structuredClone(CAMADA_ESTRELAS), structuredClone(CAMADA_ANEL)],
  };
}

function conferirEstrelas(c0, orig0) {
  assert.equal(c0.name, "Estrelas");
  assert.equal(c0.amount, 48);
  assert.equal(c0.life, 60);
  perto(c0.life_random, 0.25, 1e-4);
  assert.equal(c0.one_shot, true);
  perto(c0.explosiveness, 0.95, 1e-4);
  perto(c0.randomness, 0.3, 1e-4);
  assert.equal(c0.align_y, true);
  assert.deepEqual(c0.emission, orig0.emission);
  vetorPerto(c0.direction, [0, 1, 0], 1e-4);
  perto(c0.spread, 180, 1e-4);
  vetorPerto(c0.gravity, [0, -4.5, 0], 1e-4);
  assert.deepEqual(c0.speed, { min: 2, max: 5 });
  vetorPerto(c0.color, [4, 2.2, 0.8, 1], 1e-4);
  assert.deepEqual(c0.collision, { bounce: 0.5, friction: 0.2 });
  assert.deepEqual(c0.turbulence, orig0.turbulence);
}

function conferirMaterialEstrelas(c0) {
  assert.equal(c0.material.blend, "add");
  assert.equal(c0.material.billboard, "particles");
  assert.equal(c0.material.cull, "disabled");
  assert.equal(c0.material.priority, 2);
  assert.equal(c0.material.texture, "demo/Textures/Circle02.png");
  assert.equal(c0.material.vertex_srgb, true);
  assert.deepEqual(c0.draw, { mesh: "quad", size: [0.25, 0.5] });
  assert.equal(c0.color_ramp.length, 3);
  assert.equal(c0.color_ramp[1][1], "#ffaa33ff");
  const pico = c0.scale.curve.find((p) => Math.abs(p[0] - 0.4) < 1e-3);
  assert.ok(pico, "pico em t=0.4 preservado");
  perto(pico[1], 1.0, 1e-3);
}

test("prewarm em quadros equivale a preprocess em segundos", () => {
  const efeito = efeitoCompleto();
  Object.assign(efeito.layers[0], { one_shot: false, prewarm: 45 });
  const cena = GodotExport.exportarTscn(efeito);
  assert.match(cena, /preprocess = 0\.75/);
  assert.equal(GodotImport.importarTscn(cena, efeito.id).layers[0].prewarm, 45);
});

test("escudo mantém contraste, símbolo e onda da grade ao reimportar", () => {
  const efeito = require("../vfx/escudo_energia_3d.json");
  const cena = GodotExport.exportarTscn(efeito);
  const camadas = GodotImport.importarTscn(cena, efeito.id).layers;
  const porNome = Object.fromEntries(camadas.map(c => [c.name, c]));
  assert.equal(porNome.Fundo.material.blend, "mix");
  assert.ok(porNome.Fundo.material.priority < porNome.Brasao.material.priority);
  assert.ok(porNome.Simbolo.scale.curve.some(p => p[1] > 1));
  assert.notEqual(porNome.Simbolo.material.texture, porNome.Brasao.material.texture);
  const faiscas = porNome.FaiscasCampo;
  assert.equal(faiscas.prewarm, faiscas.life);
  assert.equal(efeito.duration % faiscas.life, 0);
  const mat = porNome.Brasao.material;
  assert.equal(mat.shader, "godot_shield");
  assert.equal(mat.billboard, "particles");
  assert.equal(mat.blend, "add");
  assert.equal(mat.cull, "disabled");
  assert.equal(mat.priority, 1);
  assert.deepEqual(mat.uniforms, efeito.layers[0].material.uniforms);
  assert.equal(porNome.Brasao.life, efeito.duration);
  assert.equal(porNome.Brasao.prewarm, efeito.duration);
});

test("round-trip preserva propriedades 3D, camera, glow e chao", () => {
  const orig = efeitoCompleto();
  const tscn = GodotExport.exportarTscn(orig);
  const reimp = GodotImport.importarTscn(tscn, orig.id);

  assert.equal(reimp.color_space, "linear");
  perto(reimp.floor, orig.floor, 1e-4);
  assert.deepEqual(reimp.glow, orig.glow);
  vetorPerto(reimp.camera.position, orig.camera.position, 1e-4);
  perto(reimp.camera.fov, orig.camera.fov, 1e-4);
  assert.equal(reimp.layers.length, 2);

  conferirEstrelas(reimp.layers[0], orig.layers[0]);
  conferirMaterialEstrelas(reimp.layers[0]);

  const c1 = reimp.layers[1];
  assert.equal(c1.name, "Anel");
  assert.deepEqual(c1.draw, { mesh: "demo/Models/Ring.obj" });
  assert.equal(c1.scale.curve_xyz.length, 3);
  perto(c1.scale.curve_xyz[0][0][1], 0.2, 1e-3);
  perto(c1.scale.curve_xyz[0][15][1], 2.0, 1e-3);
});

test("invariantes do .tscn: billboard_keep_scale, fixed_fps, seed, load_steps e dedup", () => {
  const tscn = GodotExport.exportarTscn(efeitoCompleto());
  const idx = GodotTscn.indexar(tscn);
  const exts = Object.keys(idx.exts);
  const subs = Object.keys(idx.subs);

  assert.match(tscn, new RegExp("^\\[gd_scene load_steps=" + (exts.length + subs.length + 1) + " format=3\\]"));
  assert.equal(exts.length, 2);
  assert.match(tscn, /billboard_keep_scale = true/);
  assert.match(tscn, /fixed_fps = 60/);
  assert.match(tscn, /use_fixed_seed = true/);
  assert.match(tscn, /seed = 100007/);
  assert.match(tscn, /_limits = \[0\.0, 10\.0, 0\.0, 1\.0\]/);
  assert.match(tscn, /Vector2\(0, 0\.2\), 0\.0, 2\.0, 1, 1/);
});

function testarRejeicaoCamada(base, alteracao, regex) {
  const c = Object.assign({}, base.layers[0], alteracao);
  assert.throws(() => GodotExport.exportarTscn(Object.assign({}, base, { layers: [c] })), regex);
}

test("falha alto em recursos fora do escopo v1", () => {
  const base = efeitoCompleto();

  assert.throws(() => GodotExport.exportarTscn(Object.assign({}, base, { color_space: "srgb" })), /linear/);
  assert.throws(() => GodotExport.exportarTscn(Object.assign({}, base, { motion: { velocity: [0, NaN, -5] } })), /motion\.velocity/);
  assert.throws(() => GodotExport.exportarTscn(Object.assign({}, base, { motion: "invalido" })), /motion\.velocity/);
  assert.throws(() => GodotExport.exportarTscn(Object.assign({}, base, { layers: [] })), /sem camadas/);
  assert.throws(() => GodotExport.exportarTscn(Object.assign({}, base, { layers: [{ type: "particles", name: "P2D" }] })), /não suportada/);
  assert.throws(() => GodotExport.exportarTscn(Object.assign({}, base, { layers: [base.layers[0], Object.assign({}, base.layers[0])] })), /duplicado/);
  assert.throws(() => GodotExport.exportarTscn(Object.assign({}, base, { glow: Object.assign({}, base.glow, { blend: 1 }) })), /glow\.blend/);

  testarRejeicaoCamada(base, { start: -1 }, /start/);
  testarRejeicaoCamada(base, { start: 10, end: 10 }, /end inválido/);
  testarRejeicaoCamada(base, { end: -5 }, /end inválido/);
  testarRejeicaoCamada(base, { follow: "sim" }, /follow inválido/);
  testarRejeicaoCamada(base, { material: { shader: "desconhecido" } }, /shader customizado/);
  testarRejeicaoCamada(base, { material: { shader: "godot_scroll", billboard: "enabled" } }, /billboard/);
  testarRejeicaoCamada(base, { spread: NaN }, /número inválido/);
});

test("camadas com start > 0 geram GDScript embutido, emitting = false e fazem round-trip", () => {
  const semAtraso = GodotExport.exportarTscn(efeitoCompleto());
  assert.doesNotMatch(semAtraso, /type="GDScript"/);

  const e = efeitoCompleto();
  e.layers[0].start = 0;
  e.layers[1].start = 24;
  const c2 = structuredClone(CAMADA_ANEL);
  c2.name = "Estalo";
  c2.start = 36;
  e.layers.push(c2);

  const tscn = GodotExport.exportarTscn(e);
  assert.match(tscn, /type="GDScript"/);
  assert.match(tscn, /create_timer\(delay\)/);
  assert.match(tscn, /emitting = false/);

  const reimp = GodotImport.importarTscn(tscn, e.id);
  assert.equal(reimp.layers[0].start, 0);
  assert.equal(reimp.layers[1].start, 24);
  assert.equal(reimp.layers[2].start, 36);
});

test("UI exportarGodot baixa .zip valido e exibe erro em efeito fora do escopo", (t) => {
  const e = efeitoCompleto();
  const h = harness(t, JSON.stringify(e));
  const baixados = [];
  h.ctx.GodotExportZip = GodotExportZip;
  h.ctx.Module.FS = { readFile: (p) => new Uint8Array(Buffer.from("ASSET:" + p)) };
  h.ctx.Blob = class { constructor(partes, opc) { this.dados = partes[0]; this.tipo = opc.type; } };
  h.ctx.URL = { createObjectURL: (b) => b, revokeObjectURL() {} };
  h.ctx.document.createElement = () => ({ click() { baixados.push({ nome: this.download, blob: this.href }); } });
  h.ctx.formatarErroUI = (m) => m;

  h.ctx.exportarGodot();
  assert.equal(baixados.length, 1);
  assert.equal(baixados[0].nome, "teste_export.zip");
  assert.equal(baixados[0].blob.tipo, "application/zip");
  assert.equal(baixados[0].blob.dados[0], 0x50);
  assert.equal(baixados[0].blob.dados[1], 0x4b);
  assert.equal(h.ctx.ultimoErro, "");

  h.ctx.efeito = { id: "dois_d", duration: 60, seed: 1, layers: [{ type: "particles", name: "P" }] };
  h.ctx.exportarGodot();
  assert.equal(baixados.length, 1);
  assert.match(h.ctx.ultimoErro, /Exportar Godot:.*linear/);
});

test("vfx/fogos_artificio_3d.json exporta e faz round-trip completo", () => {
  const arq = path.join(__dirname, "..", "vfx", "fogos_artificio_3d.json");
  const orig = JSON.parse(fs.readFileSync(arq, "utf8"));
  const tscn = GodotExport.exportarTscn(orig);
  const reimp = GodotImport.importarTscn(tscn, orig.id);

  assert.deepEqual(reimp.layers.map(c => c.material.texture), orig.layers.map(c => c.material.texture));
  assert.deepEqual(reimp.layers.map((c) => [c.name, c.start]), [
    ["Foguete", 0],
    ["RastroOuro", 0],
    ["FogueteNeon", 14],
    ["RastroNeon", 14],
    ["Clarao", 22],
    ["BuqueOuro", 22],
    ["RiscosOuro", 22],
    ["CintilasOuro", 24],
    ["ClaraoNeon", 34],
    ["EstalosNeon", 34],
    ["RiscosNeon", 34],
    ["CintilasNeon", 36],
  ]);
  assert.deepEqual(reimp.glow, orig.glow);
});

const CAMADA_SCROLL = {
  type: "particles3d",
  name: "Cilindro",
  start: 0,
  amount: 1,
  life: 30,
  one_shot: true,
  direction: [0, 1, 0],
  spread: 0,
  gravity: [0, 0, 0],
  speed: 0,
  scale: 1,
  color: [0, 2, 4, 1],
  draw: { mesh: "demo/Models/Cylinder.obj" },
  material: {
    shader: "godot_scroll",
    blend: "add",
    cull: "disabled",
    billboard: "none",
    priority: 1,
    uniforms: {
      Speed: [0, -2],
      MainTex: "demo/Textures/Texture04.png",
      Mask: { gradient: [[0, "#000000ff"], [1, "#ffffffff"]], from: [1, 0], to: [1, 1], repeat: 1 },
    },
  },
};

const CAMADA_DISSOLVE = {
  type: "particles3d",
  name: "Fogo",
  start: 0,
  amount: 12,
  life: 36,
  one_shot: true,
  direction: [0, 1, 0],
  spread: 30,
  gravity: [0, 0, 0],
  speed: { min: 1, max: 2 },
  scale: 1,
  color: [3, 1.5, 0.3, 1],
  draw: { mesh: "quad", size: [1, 1] },
  material: {
    shader: "godot_dissolve",
    blend: "add",
    cull: "back",
    billboard: "particles",
    priority: 0,
    uniforms: {
      MainTex: "demo/Textures/Circle02.png",
      DissolveTex: "demo/Textures/Texture04.png",
      DissolveTiling: [2, 2],
      DissolveSpeed: [0.5, -1],
      DissolveAmount: 0.65,
    },
  },
};

function conferirScroll(m0) {
  assert.equal(m0.shader, "godot_scroll");
  assert.equal(m0.blend, "add");
  assert.equal(m0.cull, "disabled");
  assert.equal(m0.billboard, "none");
  assert.equal(m0.priority, 1);
  assert.deepEqual(m0.uniforms.Speed, [0, -2]);
  assert.equal(m0.uniforms.MainTex, "demo/Textures/Texture04.png");
  assert.deepEqual(m0.uniforms.Mask.from, [1, 0]);
  assert.equal(m0.uniforms.Mask.repeat, 1);
}

function conferirDissolve(m1) {
  assert.equal(m1.shader, "godot_dissolve");
  assert.equal(m1.blend, "add");
  assert.equal(m1.cull, "back");
  assert.equal(m1.billboard, "particles");
  assert.equal(m1.uniforms.MainTex, "demo/Textures/Circle02.png");
  assert.equal(m1.uniforms.DissolveTex, "demo/Textures/Texture04.png");
  assert.deepEqual(m1.uniforms.DissolveTiling, [2, 2]);
  assert.deepEqual(m1.uniforms.DissolveSpeed, [0.5, -1]);
  perto(m1.uniforms.DissolveAmount, 0.65, 1e-4);
}

test("shaders portados godot_scroll e godot_dissolve exportam .gdshader e fazem round-trip", () => {
  const e = {
    id: "teste_shaders",
    duration: 60,
    seed: 1,
    color_space: "linear",
    layers: [structuredClone(CAMADA_SCROLL), structuredClone(CAMADA_DISSOLVE)],
  };
  const tscn = GodotExport.exportarTscn(e);
  assert.match(tscn, /type="Shader"/);
  assert.match(tscn, /type="ShaderMaterial"/);
  assert.match(tscn, /type="GradientTexture2D"/);
  assert.match(tscn, /INV_VIEW_MATRIX/);

  const reimp = GodotImport.importarTscn(tscn, e.id);
  conferirScroll(reimp.layers[0].material);
  conferirDissolve(reimp.layers[1].material);
});

function lerNomesZip(bytes) {
  const dv = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const nomes = [];
  let pos = 0;
  while (pos + 30 <= bytes.length && dv.getUint32(pos, true) === 0x04034b50) {
    const tamDados = dv.getUint32(pos + 18, true);
    const tamNome = dv.getUint16(pos + 26, true);
    nomes.push(Buffer.from(bytes.subarray(pos + 30, pos + 30 + tamNome)).toString("utf8"));
    pos += 30 + tamNome + tamDados;
  }
  return nomes;
}

test("GodotExportZip gera .zip deterministico com .tscn e assets reais", () => {
  assert.equal(GodotExportZip.crc32(new Uint8Array(Buffer.from("123456789"))), 0xcbf43926);

  const raiz = path.join(__dirname, "..");
  const fogos = JSON.parse(fs.readFileSync(path.join(raiz, "vfx", "fogos_artificio_3d.json"), "utf8"));
  const ler = (rel) => new Uint8Array(fs.readFileSync(path.join(raiz, "sprites", rel)));
  const pkg = GodotExportZip.empacotarGodot(fogos, ler);

  assert.equal(pkg.nome, "fogos_artificio_3d.zip");
  assert.deepEqual(lerNomesZip(pkg.bytes), [
    "fogos_artificio_3d.tscn",
    "presets/firework_comet.png",
    "presets/spark_hdr.png",
    "presets/flare_hdr.png",
    "presets/firework_willow.png",
    "presets/firework_streak.png",
    "presets/firework_peony.png",
  ]);

  assert.throws(() => GodotExportZip.empacotarGodot(fogos, () => null), /asset ausente/);
  assert.throws(() => GodotExportZip.criarZip([{ nome: "../fora", dados: new Uint8Array([1]) }]), /inválido/);
});

test("VFX_Sparks qualificado exporta direto sem renomear e colisao pos-sanitizacao falha alto", () => {
  const arq = path.join(__dirname, "..", "tests", "fixtures", "6g", "import_Scenes_VFX_Sparks.json");
  const sparks = JSON.parse(fs.readFileSync(arq, "utf8"));
  const tscn = GodotExport.exportarTscn(sparks);
  const reimp = GodotImport.importarTscn(tscn, "sparks_reex");
  assert.deepEqual(reimp.layers.map((l) => l.name), ["VFX_Sparks01_Sparks", "VFX_Sparks02_Sparks"]);

  const colide = structuredClone(sparks);
  colide.layers[0].name = "A/B";
  colide.layers[1].name = "A_B";
  assert.throws(() => GodotExport.exportarTscn(colide), /duplicado/);
});

test("motion, end e follow geram Mover, GDScript unificado e preservam delays no round-trip", () => {
  const corpo = Object.assign(structuredClone(CAMADA_ESTRELAS), { name: "Corpo", start: 0, end: 30, follow: true });
  const muzzle = Object.assign(structuredClone(CAMADA_ANEL), { name: "Muzzle", start: 0, end: 12, follow: false });
  const impacto = Object.assign(structuredClone(CAMADA_ANEL), { name: "Impacto", start: 30, follow: false });
  const e = { id: "proj_e6", duration: 90, seed: 7, color_space: "linear", motion: { velocity: [0, 0, -12] }, layers: [corpo, muzzle, impacto] };

  const tscn = GodotExport.exportarTscn(e);
  assert.match(tscn, /\[node name="Mover" type="Node3D" parent="\."\]/);
  assert.match(tscn, /\[node name="Corpo" type="GPUParticles3D" parent="Mover"\]/);
  assert.match(tscn, /\[node name="Muzzle" type="GPUParticles3D" parent="\."\]/);
  assert.match(tscn, /\[node name="Impacto" type="GPUParticles3D" parent="\."\]/);
  assert.match(tscn, /velocity = Vector3\(0, 0, -12\)/);
  assert.match(tscn, /delays = \{ "Impacto": 0\.5 \}/);
  assert.match(tscn, /ends = \{ "Corpo": 0\.5, "Muzzle": 0\.2 \}/);
  assert.match(tscn, /func _physics_process\(delta: float\):/);
  assert.match(tscn, /ps\.visible = false/);

  const reimp = GodotImport.importarTscn(tscn, e.id);
  assert.deepEqual(reimp.motion, e.motion);
  assert.deepEqual(reimp.layers.map(l => [l.follow, l.end]), [[true, 30], [false, 12], [false, undefined]]);
  assert.deepEqual(reimp.layers.map((l) => [l.name, l.start]), [["Corpo", 0], ["Muzzle", 0], ["Impacto", 30]]);

  const soEnd = { id: "so_end", duration: 60, seed: 1, color_space: "linear", layers: [Object.assign(structuredClone(CAMADA_ANEL), { name: "Curto", end: 18 })] };
  const tscnEnd = GodotExport.exportarTscn(soEnd);
  assert.doesNotMatch(tscnEnd, /name="Mover"/);
  assert.match(tscnEnd, /ends = \{ "Curto": 0\.3 \}/);

  const colideMover = Object.assign(structuredClone(e), { layers: [Object.assign(structuredClone(CAMADA_ANEL), { name: "Mover", follow: false })] });
  assert.throws(() => GodotExport.exportarTscn(colideMover), /duplicado/);
});
