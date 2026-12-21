const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const GodotExport = require("../web/godot_export.js");
const GodotExportZip = require("../web/godot_export_zip.js");
const GodotImport = require("../web/godot_import.js");
const GodotTscn = require("../web/godot_tscn.js");
const { carregarScripts } = require("./vm_harness.js");

function perto(a, b, tol) {
  assert.ok(Math.abs(a - b) <= (tol || 1e-4), "esperado " + a + " ~ " + b);
}

const TRILHA_COMPLETA = {
  type: "trail3d",
  name: "Rastro",
  start: 12,
  end: 48,
  follow: true,
  life: 60,
  length: 24,
  length_seconds: 0.4,
  transform: [1, 0, 0, 0, 0.5, 0, 0, 0, 1, 0, 1, 0],
  texture: "demo/Textures/Beam01.png",
  scroll: [2.5, -0.5],
  use_red_as_alpha: true,
  billboard: true,
  priority: 3,
  curve: [[0, 1], [0.5, 0.6], [1, 0]],
  color_ramp: [[0, [6, 3, 1, 1]], [0.5, [6, 3, 1, 0.25]], [1, [6, 3, 1, 0]]],
};

const TRILHA_FIXA = {
  type: "trail3d",
  name: "RastroFixo",
  start: 0,
  follow: false,
  length_seconds: 0.25,
  color_ramp: [[0, "#ffffffff"], [1, "#ff220000"]],
};

function efeitoTrilha() {
  return {
    id: "proj_trilha",
    duration: 90,
    seed: 42,
    color_space: "linear",
    motion: { velocity: [0, 0, -10] },
    layers: [structuredClone(TRILHA_COMPLETA), structuredClone(TRILHA_FIXA)],
  };
}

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

function conferirNoTrilha(no, idx) {
  assert.equal(no.tipo, "GPUParticles3D");
  assert.equal(no.pai, "Mover");
  assert.equal(no.props.trail_enabled, true);
  perto(no.props.trail_lifetime, 0.4);
  assert.equal(no.props.fixed_fps, 60);
  assert.equal(no.props.local_coords, false);
  assert.equal(no.props.transform_align, 3);
  assert.equal(no.props.emitting, false);
  assert.equal(no.props.amount, 1);
  assert.ok(no.props.lifetime >= 0.4);
  assert.equal(no.props.seed, 42);
  assert.equal(no.props.use_fixed_seed, true);

  const pm = idx.subs[no.props.process_material.id];
  assert.equal(pm.tipo, "ShaderMaterial");
  const shPm = idx.subs[pm.props.shader.id];
  assert.equal(shPm.tipo, "Shader");
  assert.match(shPm.props.code, /shader_type particles;/);
  assert.match(shPm.props.code, /TRANSFORM = ribbon_basis\(EMISSION_TRANSFORM\);/);
  assert.match(shPm.props.code, /render_mode disable_velocity;/);
  assert.match(shPm.props.code, /VELOCITY = normalize\(step_dir\)/);
  assert.equal(pm.props["shader_parameter/FaceCamera"], true);
}

function conferirMalhaTrilha(no, idx) {
  const malha = idx.subs[no.props.draw_pass_1.id];
  assert.equal(malha.tipo, "RibbonTrailMesh");
  assert.equal(malha.props.shape, 0);
  assert.equal(malha.props.size, 2);
  assert.equal(malha.props.sections, 24);
  perto(malha.props.section_length, 0.4 / 24);

  const curva = idx.subs[malha.props.curve.id];
  assert.equal(curva.tipo, "Curve");
  assert.equal(curva.props.point_count, 3);
  assert.equal(curva.props._data.length, 15);
}

function conferirMaterialTrilha(no, idx) {
  const mat = idx.subs[no.props.material_override.id];
  assert.equal(mat.tipo, "ShaderMaterial");
  assert.equal(mat.props.render_priority, 3);
  assert.deepEqual(mat.props["shader_parameter/Scroll"], [2.5, -0.5]);
  assert.equal(mat.props["shader_parameter/UseRedAsAlpha"], true);

  const tex = idx.exts[mat.props["shader_parameter/MainTex"].id];
  assert.equal(tex.tipo, "Texture2D");
  assert.equal(tex.path, "res://Textures/Beam01.png");

  const sh = idx.subs[mat.props.shader.id];
  assert.equal(sh.tipo, "Shader");
  assert.match(sh.props.code, /shader_type spatial;/);
  assert.match(sh.props.code, /render_mode blend_mix, depth_draw_opaque, cull_disabled, unshaded, particle_trails;/);
  assert.match(sh.props.code, /ALBEDO = ramp\.rgb \* tex_rgb;/);
  assert.match(sh.props.code, /ALPHA = ramp\.a \* tex_a;/);
  assert.doesNotMatch(sh.props.code, /\bCOLOR\b/);
  assert.match(sh.props.code, /uniform sampler2D ColorRamp : repeat_disable, hint_default_white;/);
  assert.match(sh.props.code, /vec2\(UV\.y, UV\.x\) - TIME \* Scroll/);
  assert.match(sh.props.code, /UseRedAsAlpha/);

  const ramp = idx.subs[mat.props["shader_parameter/ColorRamp"].id];
  assert.equal(ramp.tipo, "GradientTexture1D");
  assert.equal(ramp.props.use_hdr, true);
  const grad = idx.subs[ramp.props.gradient.id];
  assert.deepEqual(grad.props.colors.slice(0, 4), [6, 3, 1, 1]);
}

test("trail3d exporta GPUParticles3D, RibbonTrailMesh, Curve, ShaderMaterial, motion, start, end e follow", () => {
  const tscn = GodotExport.exportarTscn(efeitoTrilha());
  const idx = GodotTscn.indexar(tscn);
  const exts = Object.keys(idx.exts);
  const subs = Object.keys(idx.subs);

  assert.match(tscn, new RegExp("^\\[gd_scene load_steps=" + (exts.length + subs.length + 1) + " format=3\\]"));
  assert.match(tscn, /\[node name="Mover" type="Node3D" parent="\."\]/);
  assert.match(tscn, /delays = \{ "Rastro": 0\.2 \}/);
  assert.match(tscn, /ends = \{ "Rastro": 0\.8 \}/);
  assert.match(tscn, /velocity = Vector3\(0, 0, -10\)/);

  const no = idx.nos.find((n) => n.nome === "Rastro");
  conferirNoTrilha(no, idx);
  conferirMalhaTrilha(no, idx);
  conferirMaterialTrilha(no, idx);

  const fixa = idx.nos.find((n) => n.nome === "RastroFixo");
  assert.equal(fixa.pai, ".");
  assert.equal(fixa.props.emitting, undefined);
  assert.equal(fixa.props.transform_align, 0);
  assert.equal(idx.subs[fixa.props.process_material.id].props["shader_parameter/FaceCamera"], false);
  const matFixa = idx.subs[fixa.props.material_override.id];
  const rampFixa = idx.subs[matFixa.props["shader_parameter/ColorRamp"].id];
  assert.equal(rampFixa.props.use_hdr, undefined);
});

test("reimporta trilha fixa e rejeita uma trilha marcada com a malha desativada", () => {
  const e = efeitoTrilha();
  const cena = GodotExport.exportarTscn(e);
  const fixa = GodotImport.importarTscn(cena, e.id).layers.find(c => c.name === "RastroFixo");
  assert.equal(fixa.type, "trail3d");
  assert.equal(fixa.billboard, false);
  assert.equal(fixa.length_seconds, TRILHA_FIXA.length_seconds);
  assert.deepEqual(fixa.color_ramp, TRILHA_FIXA.color_ramp);
  const invalida = cena.replace("trail_enabled = true", "trail_enabled = false");
  assert.throws(() => GodotImport.importarTscn(invalida, e.id), /RibbonTrailMesh/);
});

test("trail3d minima sem textura, curva, rampa ou scroll deriva duracao de length", () => {
  const e = {
    id: "trilha_min",
    duration: 60,
    seed: 1,
    color_space: "linear",
    layers: [{ type: "trail3d", name: "Simples", length: 30 }],
  };
  const tscn = GodotExport.exportarTscn(e);
  const idx = GodotTscn.indexar(tscn);
  assert.equal(Object.keys(idx.exts).length, 0);

  const no = idx.nos.find((n) => n.nome === "Simples");
  perto(no.props.trail_lifetime, 0.5);
  assert.equal(no.props.local_coords, false);
  const malha = idx.subs[no.props.draw_pass_1.id];
  assert.equal(malha.props.sections, 30);
  assert.equal(malha.props.curve, undefined);
  const mat = idx.subs[no.props.material_override.id];
  assert.equal(mat.props["shader_parameter/MainTex"], undefined);
  assert.equal(mat.props["shader_parameter/ColorRamp"], undefined);
  assert.equal(mat.props["shader_parameter/UseRedAsAlpha"], undefined);
});

test("GodotExportZip coleta c.texture da trilha no .zip e falha alto em asset ausente", () => {
  const raiz = path.join(__dirname, "..");
  const ler = (rel) => new Uint8Array(fs.readFileSync(path.join(raiz, "sprites", rel)));
  const pkg = GodotExportZip.empacotarGodot(efeitoTrilha(), ler);

  assert.equal(pkg.nome, "proj_trilha.zip");
  assert.deepEqual(lerNomesZip(pkg.bytes), [
    "proj_trilha.tscn",
    "Textures/Beam01.png",
  ]);

  assert.throws(() => GodotExportZip.empacotarGodot(efeitoTrilha(), () => null), /asset ausente/);
});

test("validacao fail-loud rejeita length_seconds e scroll invalidos em trail3d", () => {
  const rodar = (camada) => GodotExport.exportarTscn({
    id: "invalido",
    duration: 60,
    seed: 1,
    color_space: "linear",
    layers: [Object.assign({ type: "trail3d", name: "T" }, camada)],
  });

  assert.throws(() => rodar({ length_seconds: 0 }), /length_seconds/);
  assert.throws(() => rodar({ length_seconds: -0.5 }), /length_seconds/);
  assert.throws(() => rodar({ length_seconds: NaN }), /length_seconds/);
  assert.throws(() => rodar({ length_seconds: Infinity }), /length_seconds/);
  assert.throws(() => rodar({ length_seconds: "0.5" }), /length_seconds/);
  assert.throws(() => rodar({}), /length_seconds/);
  assert.throws(() => rodar({ length: 0 }), /length_seconds/);
  assert.throws(() => rodar({ length_seconds: 0.5, length: -2 }), /length inválido/);
  assert.throws(() => rodar({ length_seconds: 0.5, scroll: "x" }), /scroll inválido/);
  assert.throws(() => rodar({ length_seconds: 0.5, scroll: [1] }), /scroll inválido/);
  assert.throws(() => rodar({ length_seconds: 0.5, scroll: [1, 2, 3] }), /scroll inválido/);
  assert.throws(() => rodar({ length_seconds: 0.5, scroll: [NaN, 0] }), /scroll inválido/);
  assert.throws(() => rodar({ length_seconds: 0.5, scroll: [0, Infinity] }), /scroll inválido/);
  assert.throws(() => rodar({ length_seconds: 0.5, scroll: null }), /scroll inválido/);
});

test("scripts do exportador carregam no contexto global na ordem do shell.html", () => {
  const ctx = carregarScripts({ TextEncoder }, [
    "godot_export_tscn.js",
    "godot_export_shader.js",
    "godot_export_trail.js",
    "godot_export.js",
    "godot_export_zip.js",
  ]);
  const res = ctx.GodotExport.exportarComAssets(efeitoTrilha());
  assert.match(res.tscn, /trail_enabled = true/);
  assert.match(res.tscn, /type="RibbonTrailMesh"/);
  assert.deepEqual(JSON.parse(JSON.stringify(res.assets)), [{ origem: "demo/Textures/Beam01.png", destino: "Textures/Beam01.png" }]);
});

test("Projectile01 e Projectile02 completos importam e empacotam .zip com trilhas, Mover, delays e ends", () => {
  const raiz = path.join(__dirname, "..");
  const demo = path.join(raiz, "sprites", "demo");
  const lerTxt = (p) => {
    const f = path.join(demo, p.replace(/^res:\/\//, "").replace(/^demo\//, ""));
    return fs.existsSync(f) ? fs.readFileSync(f, "utf8") : null;
  };
  const lerBin = (rel) => new Uint8Array(fs.readFileSync(path.join(raiz, "sprites", rel)));

  for (const nome of ["vfx_Projectile01", "vfx_Projectile02"]) {
    const txt = fs.readFileSync(path.join(demo, "Prefabs", nome + ".tscn"), "utf8");
    const e = GodotImport.importarTscn(txt, nome, lerTxt);
    const res = GodotExport.exportarComAssets(e);
    assert.match(res.tscn, /\[node name="Mover" type="Node3D" parent="\."\]/);
    assert.match(res.tscn, /velocity = Vector3\(0, 0, -14\)/);
    assert.match(res.tscn, /ends = \{/);
    assert.match(res.tscn, /delays = \{/);
    assert.match(res.tscn, /type="RibbonTrailMesh"/);
    assert.match(res.tscn, /render_mode blend_mix, depth_draw_opaque, cull_disabled, unshaded, particle_trails;/);
    assert.match(res.tscn, /TRANSFORM = ribbon_basis\(EMISSION_TRANSFORM\);/);
    const pkg = GodotExportZip.empacotarGodot(e, lerBin);
    assert.equal(pkg.nome, nome + ".zip");
    assert.ok(lerNomesZip(pkg.bytes).includes(nome + ".tscn"));
    assert.ok(lerNomesZip(pkg.bytes).length >= 9);
  }
});
