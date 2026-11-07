// W3: o mesmo vfx.c no desktop (parse_check) e no wasm (index.js no Node) aceita, recusa e descreve igual.
// Roda no passo de teste do preset web; o parse_check vem do preset desktop, que o portão roda antes.
"use strict";
const test = require("node:test");
const assert = require("node:assert");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");
const { spawnSync } = require("node:child_process");
const os = require("node:os");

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

// Cada fixture de paridade é recusada por um motivo (o trecho da mensagem que o parser tem de dar) e tem um conserto:
// a troca de texto {de, para} que remove só essa causa. Fixture nova entra aqui.
const MOTIVOS = {
  "end_antes_do_start.json": {
    motivo: 'campo "layers[0].end" ausente ou inválido',
    conserto: { de: '"end": 5', para: '"end": 15' },
  },
  "follow_em_2d.json": {
    motivo: 'campo "layers[0].follow" só vale em camadas 3D',
    conserto: { de: '"follow": true, ', para: "" },
  },
  "fora_de_faixa.json": {
    motivo: 'campo "duration" ausente ou inválido',
    conserto: { de: '"duration": -1', para: '"duration": 30' },
  },
  "sintaxe.json": {
    motivo: "JSON inválido",
    conserto: { de: '"layers": [', para: '"layers": []}' },
  },
  "start_fracionario.json": {
    motivo: 'campo "layers[0].start" ausente ou inválido',
    conserto: { de: '"start": 1.5', para: '"start": 1' },
  },
  "start_mais_life.json": {
    motivo: 'campo "layers[0].life" ausente ou inválido',
    conserto: { de: '"start": 600000', para: '"start": 0' },
  },
  // flash exige color e frames, por isso o conserto acrescenta esses campos além de trocar o tipo.
  "tipo_desconhecido.json": {
    motivo: 'layers[0].type "laser" ainda não suportado',
    conserto: { de: '"type": "laser"', para: '"type": "flash", "color": "#ffffff", "frames": 12' },
  },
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

// vfx_load_json do wasm sobre um texto: rc e a mensagem de erro.
function wasmTexto(M, texto) {
  const rc = M.ccall("vfx_load_json", "number", ["string"], [texto]);
  return { rc, msg: M.ccall("vfx_last_error", "string", [], []) };
}

// vfx_load_json do wasm sobre o arquivo: rc e a mensagem de erro.
function noWasm(M, rel) {
  return wasmTexto(M, fs.readFileSync(path.join(RAIZ, rel), "utf8"));
}

// parse_check do desktop sobre um texto: grava num arquivo temporário em os.tmpdir() e apaga depois.
function desktopTexto(texto) {
  const tmp = path.join(os.tmpdir(), `vfx_conserto_${process.pid}_${Date.now()}.json`);
  fs.writeFileSync(tmp, texto, "utf8");
  try {
    return desktop([tmp]);
  } finally {
    fs.rmSync(tmp, { force: true });
  }
}

function checarMotivos(M) {
  const arquivos = fs.readdirSync(path.join(RAIZ, DIR_PARIDADE)).filter((f) => f.endsWith(".json")).sort();
  assert.deepStrictEqual(arquivos, Object.keys(MOTIVOS).sort(), "fixture sem motivo na tabela, ou motivo sem fixture");
  for (const f of arquivos) {
    const rel = path.join(DIR_PARIDADE, f);
    const d = desktop([path.join(RAIZ, rel)]);
    assert.strictEqual(d.rc, 1, `${f}: o desktop tinha de recusar`);
    assert.ok(d.msg.includes(MOTIVOS[f].motivo), `${f}: motivo esperado "${MOTIVOS[f].motivo}", desktop disse "${d.msg}"`);
    const w = noWasm(M, rel);
    assert.strictEqual(w.rc, 1, `${f}: o wasm tinha de recusar`);
    assert.ok(w.msg.includes(MOTIVOS[f].motivo), `${f}: motivo do wasm, disse "${w.msg}"`);
  }
}

// O conserto tem de mudar o texto e o texto consertado tem de ser aceito pelo wasm e pelo desktop.
function checarConsertos(M) {
  for (const [f, { conserto }] of Object.entries(MOTIVOS)) {
    const original = fs.readFileSync(path.join(RAIZ, DIR_PARIDADE, f), "utf8");
    const consertado = original.replace(conserto.de, conserto.para);
    assert.notStrictEqual(consertado, original, `${f}: a troca do conserto não mudou o texto`);
    const w = wasmTexto(M, consertado);
    assert.strictEqual(w.rc, 0, `${f}: o wasm tinha de aceitar o conserto, disse "${w.msg}"`);
    const d = desktopTexto(consertado);
    assert.strictEqual(d.rc, 0, `${f}: o desktop tinha de aceitar o conserto, disse "${d.msg}"`);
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

  await t.test("cada conserto troca o texto e é aceito pelo wasm e pelo desktop", () => checarConsertos(M));

  await t.test("o corpus tem casos aceitos", () => {
    assert.ok(corpus().some((rel) => desktop([path.join(RAIZ, rel)]).rc === 0));
  });
});

// build/web não pode guardar .js velho: só a cópia de web/*.js e o index.js do Emscripten.
test("build/web tem só os web/*.js e o index.js", () => {
  assert.ok(WASM_DIR && fs.existsSync(WASM_DIR), `sem VFX_WASM_DIR: ${WASM_DIR}`);
  const js = (dir) => fs.readdirSync(dir).filter((f) => f.endsWith(".js")).sort();
  const esperado = [...js(path.join(RAIZ, "web")), "index.js"].sort();
  assert.deepStrictEqual(js(WASM_DIR), esperado, "build/web tem .js que não é de web/ nem o index.js");
});
