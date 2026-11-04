// Fase 6G, LOW #1: quadros() arredonda cada quantidade (Math.round) e o importador só emite inteiros.
// Caracterização, não Red->Green: a produção já arredondava; estes testes travam a regra contra regressão.
// Oráculos escritos à mão (segundos que não são múltiplos de 1/60). Mutantes: floor, ceil, sem arredondar, round da soma.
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
const efeito = (rel) => importarTscn(ler(rel), "teste", lerRes);
const lerMapa = (arquivos) => (res) => {
  if (!(res in arquivos)) throw new Error("não existe: " + res);
  return arquivos[res];
};
const camada = (e, nome) => {
  const c = e.layers.find((l) => l.name === nome);
  assert.ok(c, "camada " + nome + " existe");
  return c;
};
const CENA = (...blocos) => "[gd_scene load_steps=2 format=3]\n\n" + blocos.join("");
const NO = (nome, tipo, pai, linhas) =>
  '[node name="' + nome + '" type="' + tipo + '"' + (pai === undefined ? "" : ' parent="' + pai + '"') +
  "]\n" + (linhas || []).join("\n") + "\n\n";
const EXT = (tipo, id, caminho) => '[ext_resource type="' + tipo + '" path="' + caminho + '" id="' + id + '"]\n\n';

// start, end, life e duration de todo efeito são inteiros: o que o parser C aceita.
function assertInteiros(e, rotulo) {
  assert.ok(Number.isInteger(e.duration), rotulo + ": duration " + e.duration);
  for (const c of e.layers) {
    assert.ok(Number.isInteger(c.start), rotulo + " " + c.name + ": start " + c.start);
    if (c.end !== undefined) assert.ok(Number.isInteger(c.end), rotulo + " " + c.name + ": end " + c.end);
    if (c.life !== undefined) assert.ok(Number.isInteger(c.life), rotulo + " " + c.name + ": life " + c.life);
  }
}

// 0,0125 s = 0,75 quadro: round dá 1 (floor daria 0).
test("delay de 0,0125 s (0,75 quadro) vira start 1", () => {
  const e = importarTscn(CENA(
    NO("Raiz", "Node3D", undefined, ['delays = {&"P": 0.0125}']),
    NO("P", "GPUParticles3D", ".", ["lifetime = 0.5"])), "d", lerRes);
  assert.equal(camada(e, "P").start, 1);
  assertInteiros(e, "delay 0,75");
});

// 0,0208333 s = 1,25 quadro: round dá 1 (ceil daria 2).
test("delay de 0,0208333 s (1,25 quadro) vira start 1", () => {
  const e = importarTscn(CENA(
    NO("Raiz", "Node3D", undefined, ['delays = {&"P": 0.0208333}']),
    NO("P", "GPUParticles3D", ".", ["lifetime = 0.5"])), "d", lerRes);
  assert.equal(camada(e, "P").start, 1);
  assertInteiros(e, "delay 1,25");
});

// Trilha: start = round(delay do nó) + round(delay_trails_start), soma de arredondados.
function cenaTrilha(delayNo, delayTrilhas) {
  return CENA(
    EXT("Script", "p", "res://Scripts/ProjectileMove.gd"),
    EXT("Script", "g", "res://GPUTrail-main/GPUTrail3D.gd"),
    NO("Raiz", "RigidBody3D", undefined, ['script = ExtResource("p")', "delay_trails_start = " + delayTrilhas,
      'trails = [NodePath("T")]', 'delays = {&"T": ' + delayNo + "}"]),
    NO("T", "GPUParticles3D", ".", ['script = ExtResource("g")']));
}

test("trilha: 0,0125 s no nó e 0,0125 s em delay_trails_start dão 1 + 1 = 2 quadros", () => {
  const e = importarTscn(cenaTrilha(0.0125, 0.0125), "d", lerRes);
  assert.equal(camada(e, "T").start, 2);
  assertInteiros(e, "trilha 0,75 + 0,75");
});

// 0,0083 s = 0,498 quadro: 0 + 0 = 0. Round da soma (0,996 -> 1) daria 1.
test("trilha: 0,0083 s + 0,0083 s dá 0 (soma de arredondados, não round da soma)", () => {
  const e = importarTscn(cenaTrilha(0.0083, 0.0083), "d", lerRes);
  assert.equal(camada(e, "T").start, 0);
  assertInteiros(e, "trilha 0,498 + 0,498");
});

// Impacto: start = round(delay no prefab) + 90; o projétil acaba no contato (90). 0,0125 s -> 1 -> 91.
const IMPACTO = CENA(
  NO("Raiz", "Node3D", undefined, ['delays = {&"Ex": 0.0125}']),
  NO("Ex", "GPUParticles3D", ".", ["lifetime = 0.5"]));
const PROJETIL_COM_IMPACTO = CENA(
  EXT("Script", "s", "res://Scripts/ProjectileMove.gd"),
  EXT("PackedScene", "i", "res://Prefabs/Imp.tscn"),
  NO("P", "RigidBody3D", undefined, ['script = ExtResource("s")', "speed = 14.0", 'impact_prefab = ExtResource("i")']),
  NO("Faisca", "GPUParticles3D", ".", ["lifetime = 0.5"]));

test("impacto com delay de 0,0125 s no prefab: start 91 (1 + 90) e fim do projétil 90", () => {
  const e = importarTscn(PROJETIL_COM_IMPACTO, "d", lerMapa({ "res://Prefabs/Imp.tscn": IMPACTO }));
  assert.equal(camada(e, "Faisca").end, 90);
  assert.equal(camada(e, "Impact/Ex").start, 91);
  assertInteiros(e, "impacto");
});

test("prefabs reais (projéteis 01 e 02, AoE01, VFX_Sparks): todo start, end, life e duration são inteiros", () => {
  for (const rel of ["Prefabs/vfx_Projectile01.tscn", "Prefabs/vfx_Projectile02.tscn", "Prefabs/AoE01.tscn", "Scenes/VFX_Sparks.tscn"]) {
    assertInteiros(efeito(rel), rel);
  }
});

// O texto salvo não tem start nem end com ponto, e o parser C real aceita a saída (exit 0).
test("serializar a cena com delays fracionários: sem número com ponto em start/end e o parser C aceita", () => {
  const bin = process.env.VFX_PARSE_CHECK;
  assert.ok(bin, "defina VFX_PARSE_CHECK com o executável parse_check (o ctest faz isso)");
  const texto = serializar(importarTscn(cenaTrilha(0.0125, 0.0125), "d", lerRes));
  assert.doesNotMatch(texto, /"(start|end)": -?\d+\.\d+/);
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), "vfx-quadros-"));
  try {
    const arquivo = path.join(dir, "fracionaria.json");
    fs.writeFileSync(arquivo, texto + "\n");
    const r = spawnSync(bin, [arquivo], { encoding: "utf8" });
    assert.equal(r.error, undefined);
    assert.equal(r.status, 0, r.stdout);
  } finally {
    fs.rmSync(dir, { recursive: true, force: true });
  }
});
