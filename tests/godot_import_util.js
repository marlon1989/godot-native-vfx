// Helpers dos testes do importador Godot (Fase 6A): leitura de sprites/demo, cenas sintéticas e o efeito importado.
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const { importarTscn } = require("../web/godot_import.js");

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
module.exports = { ler, lerRes, efeito, camada, PREFABS, CENA, NO, SUB, EXT, RAIZ };
