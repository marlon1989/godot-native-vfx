"use strict";

// Confere a interface dos materiais reais. Não altera arquivos nem requer a demo.
const fs = require("node:fs");
const path = require("node:path");
const assert = require("node:assert/strict");
const { spawnSync } = require("node:child_process");
const root = path.resolve(__dirname, "../../../..");
const { gerarGdshader } = require(path.join(root, "web/godot_export_shader.js"));
const { classificarShader } = require(path.join(root, "web/godot_shader.js"));
const read = file => fs.readFileSync(path.join(root, file), "utf8");
const builtins = new Set(["u_time", "u_frame", "u_phase", "u_hdr", "colDiffuse"]);
const names = fs.readdirSync(path.join(root, "shaders")).filter(f => f.endsWith(".fs")).sort();
const flags = process.argv.slice(2);
assert(flags.every(f => f === "--compile"), "Uso: node check-shaders.js [--compile]");
assert(names.length, "Nenhum shader encontrado");

// Reconhece a sintaxe simples usada pelos dois mapas PORTADOS. Falha em sintaxe desconhecida.
function uniforms(code, local) {
  const clean = code.replace(/\/\*[\s\S]*?\*\/|\/\/[^\n]*/g, "");
  const entries = new Map();
  for (const [, decl] of clean.matchAll(/\buniform\s+([^;]+);/g)) {
    const m = /^(?:(?:lowp|mediump|highp)\s+)?(\w+)\s+(\w+)\s*(?:[:=][\s\S]*)?$/.exec(decl.trim());
    assert(m, "Declaração não reconhecida: " + decl);
    const [, type, id] = m;
    if (local && builtins.has(id)) continue;
    assert(!entries.has(id), "Uniform duplicado: " + id);
    entries.set(id, type);
  }
  return entries;
}

function compile(file, src) {
  const c = read("src/vfx_shader.c");
  const m = /const char \*head\s*=\s*web\s*\?\s*("[^"]*")\s*:\s*("[^"]*")/.exec(c);
  assert(m, "Rever cabeçalhos em vfx_shader_build");
  for (const header of m.slice(1).map(s => JSON.parse(s))) {
    const r = spawnSync("glslangValidator", ["--stdin", "-S", "frag"], {
      input: header + src, encoding: "utf8", windowsHide: true
    });
    if (r.error) throw r.error;
    assert.equal(r.status, 0, file + " " + header + r.stdout + r.stderr);
  }
  console.log("GLSL desktop + ES OK", file);
}

// Compare os dois registros com os arquivos. A classificação usa só os nomes.
function registry(file) {
  const table = /var PORTADOS\s*=\s*\{([\s\S]*?)\n\s*\};/.exec(read(file));
  assert(table, "Rever a leitura de PORTADOS em " + file);
  const keys = [...table[1].matchAll(/^\s*["']?(\w+)["']?\s*:/gm)].map(m => m[1]);
  assert(keys.length && new Set(keys).size === keys.length, "Rever chaves em " + file);
  return keys.sort();
}
const families = registry("web/godot_export_shader.js");
assert.deepEqual(families, registry("web/godot_shader.js"), "Famílias de importação e exportação divergem");
for (const name of names.filter(n => n.startsWith("godot_"))) {
  assert(families.includes(name.slice(0,-3)), name + " não consta nos mapas PORTADOS");
}
if (flags.includes("--compile")) {
  for (const file of names) compile(file, read("shaders/" + file));
}
const signatures = new Map();
for (const shader of families) {
  const local = uniforms(read("shaders/" + shader + ".fs"), true);
  const key = [...local.keys()].sort().join(",");
  assert(!signatures.has(key), "Mesmos nomes em " + shader + " e " + signatures.get(key));
  signatures.set(key, shader);
  for (const billboard of ["none", "particles"]) {
    for (const blend of ["mix", "add", "sub", "mul"]) {
      for (const cull of ["back", "front", "disabled"]) {
        const spec = { shader, billboard, blend, cull };
        const gd = gerarGdshader(spec);
        assert.deepEqual(uniforms(gd, false), local, "Tipos ou nomes divergentes em " + shader);
        const { defaults, ...classified } = classificarShader(gd, shader);
        assert.deepEqual(classified, spec, "Reimportação incompatível com " + JSON.stringify(spec));
      }
    }
  }
  console.log("Interface OK", shader, key, "(24 combinações)");
}
console.log("Sem teste de imagem ou compilação pelo Godot.");
