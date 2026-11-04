// T2: tools/regen_fixtures.js confere por padrão e só grava com VFX_UPDATE_BASELINE=1.
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const { spawnSync } = require("node:child_process");
const { ARQUIVOS, fixturePara, diferentes } = require("../tools/regen_fixtures.js");

const RAIZ = path.join(__dirname, "..");
const DIR = path.join(RAIZ, "tests", "fixtures", "6g");
const FERRAMENTA = path.join(RAIZ, "tools", "regen_fixtures.js");
const lerReal = (nome) => fs.readFileSync(path.join(DIR, nome), "utf8");
const semEnv = () => {
  const env = { ...process.env };
  delete env.VFX_UPDATE_BASELINE;
  return env;
};

test("as 9 fixtures versionadas batem com a receita (nenhuma difere)", () => {
  assert.equal(ARQUIVOS.length, 9);
  assert.deepEqual(diferentes(lerReal), []);
});

test("uma fixture adulterada (um byte) ou ausente é apontada pelo nome", () => {
  const alvo = fixturePara("Scenes/VFX_Sparks.tscn");
  const adulterada = (nome) => (nome === alvo ? lerReal(nome) + "\n" : lerReal(nome));
  assert.deepEqual(diferentes(adulterada), [alvo]);
  const ausente = (nome) => (nome === alvo ? null : lerReal(nome));
  assert.deepEqual(diferentes(ausente), [alvo]);
});

test("sem VFX_UPDATE_BASELINE a ferramenta só confere: exit 0 e nenhum arquivo muda", () => {
  const antes = ARQUIVOS.map((rel) => fs.statSync(path.join(DIR, fixturePara(rel))).mtimeMs);
  const r = spawnSync(process.execPath, [FERRAMENTA], { env: semEnv(), encoding: "utf8" });
  assert.equal(r.status, 0, r.stdout + r.stderr);
  assert.match(r.stdout, /^0 de 9 fixtures diferem/m);
  const depois = ARQUIVOS.map((rel) => fs.statSync(path.join(DIR, fixturePara(rel))).mtimeMs);
  assert.deepEqual(depois, antes);
});
