"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const ROOT = path.resolve(__dirname, "..");
const RAW_WASM_DIR = process.env.VFX_WASM_DIR || path.join(ROOT, "build", "web");
const WASM_DIR = path.isAbsolute(RAW_WASM_DIR) ? path.normalize(RAW_WASM_DIR) : path.resolve(ROOT, RAW_WASM_DIR);
const FIXTURE_DIR = path.join(ROOT, "tests", "fixtures", "6g");
const SHADER_DIR = path.join(ROOT, "shaders");

const FIXTURE_NAMES = [
  "import_Prefabs_AoE01.json",
  "import_Prefabs_AoE02.json",
  "import_Prefabs_vfx_Projectile01_Impact.json",
  "import_Prefabs_vfx_Projectile01_Muzzle.json",
  "import_Prefabs_vfx_Projectile02_Impact.json",
  "import_Prefabs_vfx_Projectile02_Muzzle.json",
  "import_Scenes_VFX_AoE.json",
  "import_Scenes_VFX_Projectile.json",
  "import_Scenes_VFX_Sparks.json",
];

const EXPECTED_UNIFORMS = {
  aberracao: [{ name: "u_intensity", type: "float", min: 0, max: 0.15 }],
  aura: [
    { name: "u_intensity", type: "float", min: 0, max: 3 },
    { name: "u_radius", type: "float", min: 0.05, max: 1 },
    { name: "u_color", type: "color" },
  ],
  godot_dissolve: [],
  godot_ice: [
    { name: "BreakStart", type: "float", min: 0, max: 1 },
    { name: "EdgeGlow", type: "float", min: 0, max: 2 },
  ],
  godot_phase_mask: [
    { name: "Turns", type: "float", min: -2, max: 2 },
    { name: "Reveal", type: "float", min: 0, max: 1 },
  ],
  godot_scroll: [],
  godot_shield: [
    { name: "GridScroll", type: "float", min: -4, max: 4 },
    { name: "GridIntensity", type: "float", min: 0, max: 1 },
    { name: "CellIntensity", type: "float", min: 0, max: 2 },
    { name: "HitX", type: "float", min: -1, max: 1 },
    { name: "HitY", type: "float", min: -1, max: 1 },
    { name: "WaveWidth", type: "float", min: 0, max: 0.06 },
    { name: "WaveSpeed", type: "float", min: 0, max: 6 },
    { name: "WaveIntensity", type: "float", min: 0, max: 2 },
  ],
  onda_choque: [
    { name: "u_intensity", type: "float", min: 0, max: 5 },
    { name: "u_radius", type: "float", min: 0, max: 1 },
    { name: "u_tint", type: "color" },
  ],
};

function loadWasm() {
  return new Promise((resolve, reject) => {
    const previousCwd = process.cwd();
    const restoreCwd = () => process.chdir(previousCwd);
    process.chdir(WASM_DIR);
    Object.assign(globalThis, {
      require,
      __dirname: WASM_DIR,
      __filename: path.join(WASM_DIR, "index.js"),
    });
    globalThis.Module = {
      noInitialRun: true,
      print() {},
      printErr() {},
      onRuntimeInitialized() { restoreCwd(); resolve(globalThis.Module); },
      onAbort(reason) { restoreCwd(); reject(new Error(String(reason))); },
    };
    try {
      const source = fs.readFileSync(path.join(WASM_DIR, "index.js"), "utf8");
      vm.runInThisContext(source, { filename: path.join(WASM_DIR, "index.js") });
    } catch (error) {
      restoreCwd();
      reject(error);
    }
  });
}

function lastError(module) {
  return module.ccall("vfx_last_error", "string", [], []);
}

function loadJson(module, text, label) {
  const rc = module.ccall("vfx_load_json", "number", ["string"], [text]);
  assert.equal(rc, 0, `${label}: vfx_load_json falhou: ${lastError(module)}`);
}

function seek(module, value) {
  module.ccall("vfx_seek", null, ["number"], [value]);
  return module.ccall("vfx_frame", "number", [], []);
}

function setParam(module, layer, paramPath, value) {
  module.ccall("vfx_set_param", null, ["number", "string", "number"], [layer, paramPath, value]);
}

function readFixtures() {
  const found = fs.readdirSync(FIXTURE_DIR).filter((name) => /^import_.*\.json$/.test(name)).sort();
  assert.deepEqual(found, [...FIXTURE_NAMES].sort(), "corpus 6g mudou sem atualizar o teste WASM");
  return FIXTURE_NAMES.map((name) => {
    const text = fs.readFileSync(path.join(FIXTURE_DIR, name), "utf8");
    const parsed = JSON.parse(text);
    return { name, text, duration: parsed.duration };
  });
}

function checkFixtures(module, fixtures) {
  for (const fixture of fixtures) {
    loadJson(module, fixture.text, fixture.name);
    assert.equal(lastError(module), "", `${fixture.name}: erro residual`);
    assert.equal(seek(module, 0), 0, `${fixture.name}: ponteiro/frame corrompido`);
  }
}

function apiEffect(seed = 3, duration = 40) {
  return JSON.stringify({
    id: "wasm_api",
    duration,
    seed,
    layers: [{
      type: "particles",
      burst: 8,
      life: { min: 5, max: 10 },
      speed: { min: 10, max: 20 },
      angle: { min: 0, max: 360 },
      scale: { min: 1, max: 1 },
    }],
  });
}

function checkTimeline(module) {
  loadJson(module, apiEffect(), "efeito da linha do tempo");
  for (const frame of [0, 1, 17, 39, 40]) assert.equal(seek(module, frame), frame, `seek(${frame}) inexato`);
  assert.equal(seek(module, 19), 19);
  module.ccall("vfx_pause", null, [], []);
  module.ccall("vfx_play", null, ["number"], [0]);
  assert.equal(module.ccall("vfx_frame", "number", [], []), 19, "play após pause não retomou o frame");
  module.ccall("vfx_play", null, ["number"], [0]);
  assert.equal(module.ccall("vfx_frame", "number", [], []), 0, "play ativo não reiniciou");
}

function checkCamera(module) {
  const effect = { id: "wasm_camera", duration: 60, seed: 1, layers: [{ type: "particles3d", life: 30, amount: 8 }] };
  loadJson(module, JSON.stringify(effect), "efeito da câmera");
  const baseline = module.HEAPU8.buffer.byteLength;
  const types = ["number", "number", "number"];
  for (let i = 0; i < 100; i++) {
    module.ccall("vfx_view_camera_pos", null, types, [5, 2, 6 + i]);
    assert.equal(lastError(module), "", "posição deixou erro no runtime");
    module.ccall("vfx_view_camera_target", null, types, [0, 0, 0]);
    assert.equal(lastError(module), "", "alvo deixou erro no runtime");
    module.ccall("vfx_view_camera_reset", null, [], []);
    assert.equal(lastError(module), "", "reset deixou erro no runtime");
  }
  assert.equal(module.HEAPU8.buffer.byteLength, baseline, "exports de câmera aumentaram o heap");
}

function checkDynamicParams(module) {
  loadJson(module, apiEffect(97, 73), "efeito com seed/duração mutadas");
  assert.equal(seek(module, 73), 73, "duração mutada não chegou ao runtime");
  assert.equal(seek(module, 19), 19);
  setParam(module, 0, "speed.max", 25);
  assert.equal(lastError(module), "", "speed.max válido foi recusado");
  setParam(module, 0, "speed.min", 22);
  assert.equal(lastError(module), "", "speed.max não foi aplicado antes de speed.min");
  assert.equal(module.ccall("vfx_frame", "number", [], []), 19, "set_param alterou o frame");
  setParam(module, 0, "speed.max", 21);
  assert.match(lastError(module), /min maior que max/, "parâmetro inválido não foi recusado");
  assert.equal(module.ccall("vfx_frame", "number", [], []), 19, "erro de parâmetro alterou o frame");
}

function shaderNames() {
  return fs.readdirSync(SHADER_DIR).filter((name) => name.endsWith(".fs")).map((name) => path.basename(name, ".fs")).sort();
}

function checkUniformShape(uniforms, shader) {
  assert.ok(Array.isArray(uniforms), `${shader}: reflexão não retornou array`);
  for (const uniform of uniforms) {
    assert.equal(typeof uniform.name, "string", `${shader}: uniform sem nome`);
    assert.ok(uniform.type === "float" || uniform.type === "color", `${shader}: tipo inválido`);
    if (uniform.type === "color") continue;
    assert.ok(Number.isFinite(uniform.min) && Number.isFinite(uniform.max), `${shader}: faixa inválida`);
    assert.ok(uniform.min < uniform.max, `${shader}: faixa invertida`);
  }
}

function loadShader(module, name) {
  const source = fs.readFileSync(path.join(SHADER_DIR, `${name}.fs`), "utf8");
  const rc = module.ccall("vfx_load_shader", "number", ["string", "string"], [name, source]);
  assert.equal(rc, 0, `${name}.fs: vfx_load_shader falhou: ${lastError(module)}`);
}

function reflectedUniforms(module, name) {
  const effect = JSON.stringify({ id: `shader_${name}`, duration: 60, seed: 1, layers: [{ type: "shader", shader: name }] });
  loadJson(module, effect, `camada ${name}`);
  const text = module.ccall("vfx_shader_uniforms_json", "string", ["number"], [0]);
  return JSON.parse(text);
}

function checkShaderEviction(module) {
  const src = "in vec2 fragTexCoord;\nin vec4 fragColor;\nout vec4 finalColor;\nvoid main() { finalColor = vec4(1.0); }\n";
  loadJson(module, JSON.stringify({ id: "vazio", duration: 10, seed: 1, layers: [] }), "limpar pins");
  for (let i = 0; i < 33; i++) {
    const rc = module.ccall("vfx_load_shader", "number", ["string", "string"], [`ev_${i}`, src]);
    assert.equal(rc, 0, `ev_${i}: vfx_load_shader falhou`);
  }
  assert.equal(module.ccall("vfx_shader_missing", "number", ["string"], ["ev_0"]), 1, "ev_0 deveria ter sido evictado");
  assert.equal(module.ccall("vfx_shader_missing", "number", ["string"], ["ev_32"]), 0, "ev_32 deveria estar residente");
  assert.equal(module.ccall("vfx_load_shader", "number", ["string", "string"], ["ev_0", src]), 0, "reinstalar ev_0");
  assert.equal(module.ccall("vfx_shader_missing", "number", ["string"], ["ev_0"]), 0, "ev_0 voltou a residir");
}

function checkShaders(module) {
  const names = shaderNames();
  assert.deepEqual(names, Object.keys(EXPECTED_UNIFORMS).sort(), "lista de shaders mudou sem oráculo de reflexão");
  for (const name of names) loadShader(module, name);
  for (const name of names) {
    const uniforms = reflectedUniforms(module, name);
    checkUniformShape(uniforms, name);
    assert.deepEqual(uniforms, EXPECTED_UNIFORMS[name], `${name}: metadados divergentes`);
  }
}

function enduranceCycle(module, fixture, cycle) {
  loadJson(module, fixture.text, `ciclo ${cycle} / ${fixture.name}`);
  const target = (cycle * 7) % (Math.min(fixture.duration, 60) + 1);
  assert.equal(seek(module, target), target, `ciclo ${cycle}: seek corrompido`);
  assert.equal(lastError(module), "", `ciclo ${cycle}: ponteiro de erro corrompido`);
  const schema = module.ccall("vfx_schema_json", "string", [], []);
  assert.equal(typeof JSON.parse(schema), "object", `ciclo ${cycle}: ponteiro do schema corrompido`);
}

function checkEndurance(module, fixtures) {
  for (let pass = 0; pass < 2; pass++) {
    for (let i = 0; i < fixtures.length; i++) enduranceCycle(module, fixtures[i], pass * fixtures.length + i);
  }
  const baseline = module.HEAPU8.buffer.byteLength;
  for (let cycle = 0; cycle < 100; cycle++) enduranceCycle(module, fixtures[cycle % fixtures.length], cycle);
  const after = module.HEAPU8.buffer.byteLength;
  assert.equal(after, baseline, `heap cresceu de ${baseline} para ${after} após aquecimento; possível vazamento`);
}

test("blindagem da API e memória no WebAssembly", async (t) => {
  assert.ok(fs.existsSync(path.join(WASM_DIR, "index.js")), `sem index.js em ${WASM_DIR}`);
  assert.ok(fs.existsSync(path.join(WASM_DIR, "index.data")), `sem index.data em ${WASM_DIR}`);
  const module = await loadWasm();
  const fixtures = readFixtures();
  await t.test("carrega os nove prefabs e cenas 6g", () => checkFixtures(module, fixtures));
  await t.test("controla play, pause, seek e frame", () => checkTimeline(module));
  await t.test("chama os três exports de câmera sem erro ou crescimento do heap", () => checkCamera(module));
  await t.test("muta seed, duração e parâmetros vivos", () => checkDynamicParams(module));
  await t.test("carrega e reflete todos os shaders", () => checkShaders(module));
  await t.test("resiste a 100 trocas sem crescimento do heap", () => checkEndurance(module, fixtures));
  await t.test("evicta shaders LRU acima de 32 e sinaliza ausencia", () => checkShaderEviction(module));
});
