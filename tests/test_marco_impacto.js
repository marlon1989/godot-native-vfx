"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const { spawnSync } = require("node:child_process");
const { readFileSync, mkdtempSync, writeFileSync, rmSync } = require("node:fs");
const { tmpdir } = require("node:os");
const { join } = require("node:path");
const { presetImpacto, opcoesImpacto } = require("../web/marco_impacto.js");
const { prepararGodot, empacotarGodot } = require("../web/godot_export_zip.js");

test("preset é aceito pelo runtime", () => {
  assert.ok(process.env.VFX_PARSE_CHECK, "VFX_PARSE_CHECK é obrigatório");
  const dir = mkdtempSync(join(tmpdir(), "impacto-"));
  try {
    const arquivo = join(dir, "base.json");
    writeFileSync(arquivo, JSON.stringify(presetImpacto("base")));
    const r = spawnSync(process.env.VFX_PARSE_CHECK, [arquivo], { encoding: "utf8" });
    assert.equal(r.status, 0, r.stderr || r.stdout || String(r.error));
  } finally { rmSync(dir, { recursive: true }); }
});

test("pacote jogável mantém assets relativos ao ZIP e resolve destino aninhado", () => {
  const ef = presetImpacto("base"), ler = (p) => readFileSync(join(__dirname, "../sprites", p));
  ef.glow = { enabled: true };
  ef.floor = -1;
  const opcoes = opcoesImpacto("vfx/impactos/base");
  const pacote = prepararGodot(ef, ler, opcoes);
  const cena = Buffer.from(pacote.entradas[0].dados).toString();
  assert.match(cena, /res:\/\/vfx\/impactos\/base\/Textures\/Texture04\.png/);
  assert.doesNotMatch(cena, /Camera3D|WorldEnvironment|GPUParticlesCollisionBox3D/);
  assert.equal(pacote.entradas[1].nome, "Textures/Texture04.png");
  assert.equal(empacotarGodot(ef, ler, opcoes).nome, "base.zip");
  assert.throws(() => prepararGodot(ef, () => null, opcoes), /asset ausente/);
  assert.throws(() => opcoesImpacto("vfx/../base"), /pasta relativa/);
});
