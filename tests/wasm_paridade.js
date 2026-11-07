// W3: o mesmo vfx.c no desktop (parse_check) e no wasm (index.js no Node) aceita, recusa e descreve igual.
// Roda no passo de teste do preset web; o parse_check vem do preset desktop, que o portão roda antes.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");
const { spawnSync } = require("node:child_process");

const RAIZ = path.resolve(__dirname, "..");
const WASM_DIR = process.env.VFX_WASM_DIR;
const PARSE_CHECK = process.env.VFX_PARSE_CHECK;

// O index.js declara "var Module"; no require ele ficaria preso ao escopo do módulo, então roda no contexto global.
function carregarWasm() {
  return new Promise((resolve, reject) => {
    const antes = process.cwd();
    process.chdir(WASM_DIR); // o index.data é lido por caminho relativo
    Object.assign(globalThis, { require, __dirname: WASM_DIR, __filename: path.join(WASM_DIR, "index.js") });
    globalThis.Module = {
      noInitialRun: true, print() {}, printErr() {},
      onRuntimeInitialized() { process.chdir(antes); resolve(globalThis.Module); },
      onAbort: reject,
    };
    vm.runInThisContext(fs.readFileSync(path.join(WASM_DIR, "index.js"), "utf8"), { filename: "index.js" });
  });
}

// Protocolo do parse_check: rc 0 aceito, rc 1 recusado com a mensagem e um fim de linha no stdout.
function desktop(args) {
  const r = spawnSync(PARSE_CHECK, args, { encoding: "utf8" });
  assert.ok(r.status === 0 || r.status === 1, `parse_check ${args.join(" ")}: status ${r.status} ${r.error || ""}`);
  return { rc: r.status, msg: r.stdout.replace(/\r?\n$/, "") };
}

// Cada fixture de paridade é recusada por um motivo: o trecho da mensagem que o parser tem de dar. Fixture nova entra aqui.
const MOTIVOS = {
  "end_antes_do_start.json": 'campo "layers[0].end" ausente ou inválido',
  "follow_em_2d.json": 'campo "layers[0].follow" só vale em camadas 3D',
  "fora_de_faixa.json": 'campo "duration" ausente ou inválido',
  "sintaxe.json": "JSON inválido",
  "start_fracionario.json": 'campo "layers[0].start" ausente ou inválido',
  "start_mais_life.json": 'campo "layers[0].life" ausente ou inválido',
  "tipo_desconhecido.json": 'layers[0].type "laser" ainda não suportado',
};
const DIR_PARIDADE = "tests/fixtures/paridade";

function corpus() {
  const de = (dir, filtro) => fs.readdirSync(path.join(RAIZ, dir)).filter(filtro).map((f) => path.join(dir, f));
  return [
    ...de("vfx", (f) => f.endsWith(".json")),
    ...de("tests/fixtures/6g", (f) => f.startsWith("import_") && f.endsWith(".json")),
    ...de("tests/fixtures/paridade", (f) => f.endsWith(".json")),
  ];
}

// vfx_load_json do wasm sobre o arquivo: rc e a mensagem de erro.
function noWasm(M, rel) {
  const rc = M.ccall("vfx_load_json", "number", ["string"], [fs.readFileSync(path.join(RAIZ, rel), "utf8")]);
  return { rc, msg: M.ccall("vfx_last_error", "string", [], []) };
}

function checarMotivos(M) {
  const arquivos = fs.readdirSync(path.join(RAIZ, DIR_PARIDADE)).filter((f) => f.endsWith(".json")).sort();
  assert.deepStrictEqual(arquivos, Object.keys(MOTIVOS).sort(), "fixture sem motivo na tabela, ou motivo sem fixture");
  for (const f of arquivos) {
    const rel = path.join(DIR_PARIDADE, f);
    const d = desktop([path.join(RAIZ, rel)]);
    assert.strictEqual(d.rc, 1, `${f}: o desktop tinha de recusar`);
    assert.ok(d.msg.includes(MOTIVOS[f]), `${f}: motivo esperado "${MOTIVOS[f]}", desktop disse "${d.msg}"`);
    const w = noWasm(M, rel);
    assert.strictEqual(w.rc, 1, `${f}: o wasm tinha de recusar`);
    assert.ok(w.msg.includes(MOTIVOS[f]), `${f}: motivo do wasm, disse "${w.msg}"`);
  }
}

test("paridade desktop × wasm", async (t) => {
  assert.ok(WASM_DIR && fs.existsSync(path.join(WASM_DIR, "index.js")), `sem index.js em ${WASM_DIR}`);
  assert.ok(PARSE_CHECK && fs.existsSync(PARSE_CHECK), `sem parse_check em ${PARSE_CHECK}`);
  const M = await carregarWasm();

  await t.test("schema idêntico", () => {
    const d = spawnSync(PARSE_CHECK, ["--schema"], { encoding: "utf8" });
    assert.strictEqual(d.status, 0);
    assert.strictEqual(M.ccall("vfx_schema_json", "string", [], []), d.stdout);
  });

  for (const rel of corpus()) {
    await t.test(rel, () => {
      const d = desktop([path.join(RAIZ, rel)]);
      const w = noWasm(M, rel);
      assert.deepStrictEqual({ aceito: w.rc === 0, msg: w.msg }, { aceito: d.rc === 0, msg: d.rc === 0 ? "" : d.msg });
    });
  }

  await t.test("cada fixture de paridade tem motivo e é recusada por ele, no desktop e no wasm", () => checarMotivos(M));

  await t.test("o corpus tem casos aceitos", () => {
    assert.ok(corpus().some((rel) => desktop([path.join(RAIZ, rel)]).rc === 0));
  });
});
