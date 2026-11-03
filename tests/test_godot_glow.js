// Fase 6F: "glow" da raiz pelo WorldEnvironment (Environment.glow_*). Os prefabs reais de sprites/demo têm glow_enabled.
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const { importarTscn } = require("../web/godot_import.js");

const DEMO = path.join(__dirname, "..", "sprites", "demo");
const ler = (rel) => fs.readFileSync(path.join(DEMO, rel), "utf8");
const lerRes = (res) => ler(res.replace("res://", ""));
const efeito = (rel, id) => importarTscn(ler(rel), id || "teste", lerRes);

const CENA = (...blocos) => "[gd_scene load_steps=2 format=3]\n\n" + blocos.join("");
const NO = (nome, tipo, pai, linhas) =>
  '[node name="' + nome + '" type="' + tipo + '"' + (pai === undefined ? "" : ' parent="' + pai + '"') +
  "]\n" + (linhas || []).join("\n") + "\n\n";
const SUB = (tipo, id, linhas) => '[sub_resource type="' + tipo + '" id="' + id + '"]\n' + (linhas || []).join("\n") + "\n\n";

test("prefabs reais com WorldEnvironment: glow presente com defaults do demo", () => {
  const e = efeito("Scenes/VFX_AoE.tscn");
  assert.ok(e.glow, "glow presente");
  assert.equal(e.glow.threshold, 0.5);
  assert.equal(e.glow.scale, 1.5);
  assert.equal(e.glow.intensity, 0.1);
  assert.deepEqual(e.glow.levels, [0.13, 0.25]);
});

test("sem WorldEnvironment: sem glow", () => {
  const e = importarTscn(CENA(NO("Raiz", "Node3D", undefined, [])), "d");
  assert.equal(e.glow, undefined);
});

test("WorldEnvironment com glow_enabled=false: sem glow", () => {
  const e = importarTscn(CENA(
    SUB("Environment", "E", ["glow_enabled = false"]),
    NO("WE", "WorldEnvironment", ".", ['environment = SubResource("E")'])), "d");
  assert.equal(e.glow, undefined);
});

test("glow na raiz do efeito, não nas camadas", () => {
  const e = efeito("Scenes/VFX_AoE.tscn");
  assert.ok(e.glow);
  e.layers.forEach((l) => assert.equal(l.glow, undefined));
});
