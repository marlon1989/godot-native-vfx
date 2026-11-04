// Fase 6F: "glow" da raiz pelo WorldEnvironment (Environment.glow_*). Os prefabs reais de sprites/demo têm glow_enabled.
// Padrões das chaves que faltam: os do Godot 4.4 (o Godot não grava a propriedade que vale o padrão), não os do demo.
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const { spawnSync } = require("node:child_process");
const { importarTscn } = require("../web/godot_import.js");
const { serializar } = require("../web/efeito.js");

const DEMO = path.join(__dirname, "..", "sprites", "demo");
const ler = (rel) => fs.readFileSync(path.join(DEMO, rel), "utf8");
const lerRes = (res) => ler(res.replace("res://", ""));
const efeito = (rel, id) => importarTscn(ler(rel), id || "teste", lerRes);

const CENA = (...blocos) => "[gd_scene load_steps=2 format=3]\n\n" + blocos.join("");
const NO = (nome, tipo, pai, linhas) =>
  '[node name="' + nome + '" type="' + tipo + '"' + (pai === undefined ? "" : ' parent="' + pai + '"') +
  "]\n" + (linhas || []).join("\n") + "\n\n";
const SUB = (tipo, id, linhas) => '[sub_resource type="' + tipo + '" id="' + id + '"]\n' + (linhas || []).join("\n") + "\n\n";
const RAIZ = NO("Raiz", "Node3D", undefined, []);
// Cena com um Environment cujas únicas propriedades são as de `linhas`.
const comAmbiente = (...linhas) =>
  importarTscn(CENA(SUB("Environment", "E", linhas), RAIZ, NO("WE", "WorldEnvironment", ".", ['environment = SubResource("E")'])), "d");

test("os 3 prefabs reais com WorldEnvironment: glow com os valores do demo, na raiz e não nas camadas", () => {
  for (const nome of ["VFX_AoE", "VFX_Projectile", "VFX_Sparks"]) {
    const e = efeito("Scenes/" + nome + ".tscn");
    assert.deepEqual(e.glow, { enabled: true, threshold: 0.5, scale: 1.5, intensity: 0.1, levels: [0, 0.8, 0.4, 0.1, 0, 0.13, 0.25], blend: 0 }, nome);
    e.layers.forEach((l) => assert.equal(l.glow, undefined));
  }
});

test("sem WorldEnvironment: sem glow, e o resto do efeito continua", () => {
  const e = importarTscn(CENA(NO("Raiz", "Node3D", undefined, [])), "d");
  assert.equal(e.glow, undefined);
  assert.equal(e.id, "d");
  assert.equal(e.duration, 60);
  assert.deepEqual(e.layers, []);
});

test("WorldEnvironment com glow_enabled=false, ou sem a chave (padrão do Godot: falso): sem glow", () => {
  assert.equal(comAmbiente("glow_enabled = false").glow, undefined);
  assert.equal(comAmbiente("glow_intensity = 0.5").glow, undefined);
});

test("valores fora do padrão: cada chave vai para o seu campo (threshold, scale, intensity, levels 6 e 7)", () => {
  const e = comAmbiente("glow_enabled = true", "glow_hdr_threshold = 0.62", "glow_hdr_scale = 2.25", "glow_intensity = 0.37",
    "glow_levels/6 = 0.3", "glow_levels/7 = 0.4", "glow_blend_mode = 0");
  assert.deepEqual(e.glow, { enabled: true, threshold: 0.62, scale: 2.25, intensity: 0.37, levels: [0, 0.8, 0.4, 0.1, 0, 0.3, 0.4], blend: 0 });
});

test("chave que falta vale o padrão do Godot 4.7.2: threshold 1, scale 2, intensity 0.3, levels 2, 3 e 4 = 0.8, 0.4, 0.1", () => {
  const e = comAmbiente("glow_enabled = true", "glow_blend_mode = 0");
  assert.deepEqual(e.glow, { enabled: true, threshold: 1, scale: 2, intensity: 0.3, levels: [0, 0.8, 0.4, 0.1, 0, 0, 0], blend: 0 });
  const p = comAmbiente("glow_enabled = true", "glow_blend_mode = 0", "glow_intensity = 0.37");
  assert.deepEqual(p.glow, { enabled: true, threshold: 1, scale: 2, intensity: 0.37, levels: [0, 0.8, 0.4, 0.1, 0, 0, 0], blend: 0 });
});

test("glow_levels/1..7 explícitos: cada um no seu índice (cada valor distinto)", () => {
  const linhas = [1, 2, 3, 4, 5, 6, 7].map((i) => "glow_levels/" + i + " = 0." + i);
  const e = comAmbiente("glow_enabled = true", "glow_blend_mode = 0", ...linhas);
  assert.deepEqual(e.glow.levels, [0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7]);
});

test("modo de mistura que não é o aditivo é erro (o padrão do 4.7.2 é soft light = 1), como o shader não portado", () => {
  assert.throws(() => comAmbiente("glow_enabled = true"), /glow_blend_mode 1/);
  assert.throws(() => comAmbiente("glow_enabled = true", "glow_blend_mode = 1"), /glow_blend_mode 1/);
  assert.throws(() => comAmbiente("glow_enabled = true", "glow_blend_mode = 2"), /glow_blend_mode 2/);
});

test("propriedades que mudam a conta e não são portadas: erro com o nome; os padrões escritos são aceitos", () => {
  assert.throws(() => comAmbiente("glow_enabled = true", "glow_blend_mode = 0", "glow_strength = 2"), /glow_strength/);
  assert.throws(() => comAmbiente("glow_enabled = true", "glow_blend_mode = 0", "glow_bloom = 0.1"), /glow_bloom/);
  assert.throws(() => comAmbiente("glow_enabled = true", "glow_blend_mode = 0", "glow_hdr_luminance_cap = 6"), /glow_hdr_luminance_cap/);
  assert.throws(() => comAmbiente("glow_enabled = true", "glow_blend_mode = 0", "glow_normalized = true"), /glow_normalized/);
  assert.throws(() => comAmbiente("glow_enabled = true", "glow_blend_mode = 0", 'glow_map = ExtResource("1")'), /glow_map/);
  const ok = comAmbiente("glow_enabled = true", "glow_blend_mode = 0", "glow_hdr_luminance_cap = 12", "glow_strength = 1");
  assert.deepEqual(ok.glow, { enabled: true, threshold: 1, scale: 2, intensity: 0.3, levels: [0, 0.8, 0.4, 0.1, 0, 0, 0], blend: 0 });
});

// Ida e volta: o texto que a página salva com valores fora do padrão passa no parser C real (VFX_PARSE_CHECK).
test("glow fora do padrão: o texto salvo tem todas as chaves e o parser C real aceita", () => {
  const bin = process.env.VFX_PARSE_CHECK;
  assert.ok(bin, "defina VFX_PARSE_CHECK com o executável parse_check (o ctest faz isso)");
  const e = comAmbiente("glow_enabled = true", "glow_hdr_threshold = 0.62", "glow_hdr_scale = 2.25", "glow_intensity = 0.37",
    "glow_levels/6 = 0.3", "glow_levels/7 = 0.4", "glow_blend_mode = 0");
  const texto = serializar(e) + "\n";
  for (const trecho of ['"enabled": true', '"threshold": 0.62', '"scale": 2.25', '"intensity": 0.37', '"levels": [0,0.8,0.4,0.1,0,0.3,0.4]', '"blend": 0']) {
    assert.ok(texto.includes(trecho), "texto salvo traz " + trecho);
  }
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), "vfx-glow-"));
  try {
    const arquivo = path.join(dir, "g.json");
    fs.writeFileSync(arquivo, texto);
    const r = spawnSync(bin, [arquivo], { encoding: "utf8" });
    assert.equal(r.error, undefined);
    assert.equal(r.status, 0, r.stdout);
  } finally {
    fs.rmSync(dir, { recursive: true, force: true });
  }
});
