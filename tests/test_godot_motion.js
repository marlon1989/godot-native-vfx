// Fase 6E: "motion" da raiz pelo script ProjectileMove.gd (velocity [0,0,-speed], o FORWARD do Godot). Os prefabs são
// os reais de sprites/demo (sem pular: se faltarem, o teste falha); as cenas sintéticas cobrem só a regra.
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const { importarTscn } = require("../web/godot_import.js");

const DEMO = path.join(__dirname, "..", "sprites", "demo");
const ler = (rel) => fs.readFileSync(path.join(DEMO, rel), "utf8");
const lerRes = (res) => ler(res.replace("res://", ""));
const efeito = (rel, id) => importarTscn(ler(rel), id || "teste", lerRes);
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

test("Projectile01 e Projectile02: raiz com ProjectileMove.gd e speed 14 dá motion.velocity [0,0,-14]", () => {
  assert.deepEqual(efeito("Prefabs/vfx_Projectile01.tscn").motion, { velocity: [0, 0, -14] });
  assert.deepEqual(efeito("Prefabs/vfx_Projectile02.tscn").motion, { velocity: [0, 0, -14] });
});

test("raiz com ProjectileMove.gd: velocity [0,0,-speed] com o speed da raiz", () => {
  const e = importarTscn(CENA(
    EXT("Script", "p", "res://Scripts/ProjectileMove.gd"),
    NO("Raiz", "RigidBody3D", undefined, ['script = ExtResource("p")', "speed = 3.0"]),
    NO("P", "GPUParticles3D", ".", [])), "d", lerRes);
  assert.deepEqual(e.motion, { velocity: [0, 0, -3] });
});

test("ProjectileMove sem speed na raiz: velocity [0,0,-10], o padrão do script", () => {
  const e = importarTscn(CENA(
    EXT("Script", "p", "res://Scripts/ProjectileMove.gd"),
    NO("Raiz", "RigidBody3D", undefined, ['script = ExtResource("p")']),
    NO("P", "GPUParticles3D", ".", [])), "d", lerRes);
  assert.deepEqual(e.motion, { velocity: [0, 0, -10] });
});

test("Projectile01 e Projectile02: TrailBright e TrailDark começam em round(0,02 · 60) = 1 quadro (delay_trails_start)", () => {
  for (const rel of ["Prefabs/vfx_Projectile01.tscn", "Prefabs/vfx_Projectile02.tscn"]) {
    const e = efeito(rel);
    assert.equal(camada(e, "TrailBright").start, 1, rel + ": TrailBright");
    assert.equal(camada(e, "TrailDark").start, 1, rel + ": TrailDark");
  }
});

test("delay_trails_start: só os trail3d listados em trails da raiz atrasam o start (0,5 s = 30 quadros)", () => {
  const e = importarTscn(CENA(
    EXT("Script", "p", "res://Scripts/ProjectileMove.gd"),
    EXT("Script", "g", "res://GPUTrail-main/GPUTrail3D.gd"),
    NO("Raiz", "RigidBody3D", undefined, ['script = ExtResource("p")', "delay_trails_start = 0.5", 'trails = [NodePath("T")]']),
    NO("T", "GPUParticles3D", ".", ['script = ExtResource("g")']),
    NO("U", "GPUParticles3D", ".", ['script = ExtResource("g")'])), "d", lerRes);
  assert.equal(camada(e, "T").start, 30);
  assert.equal(camada(e, "U").start, 0);
});

test("prefabs reais sem ProjectileMove.gd (AoE01 e VFX_Sparks) não ganham motion", () => {
  assert.equal(efeito("Prefabs/AoE01.tscn").motion, undefined);
  assert.equal(efeito("Scenes/VFX_Sparks.tscn").motion, undefined);
});

test("raiz sem ProjectileMove.gd, ou sem script, não ganha motion", () => {
  const outro = importarTscn(CENA(
    EXT("Script", "o", "res://Scripts/Outro.gd"),
    NO("Raiz", "Node3D", undefined, ['script = ExtResource("o")', "speed = 3.0"]),
    NO("P", "GPUParticles3D", ".", [])), "d", lerRes);
  assert.equal(outro.motion, undefined);
  const semScript = importarTscn(CENA(
    NO("Raiz", "Node3D", undefined, ["speed = 3.0"]),
    NO("P", "GPUParticles3D", ".", [])), "d", lerRes);
  assert.equal(semScript.motion, undefined);
});
