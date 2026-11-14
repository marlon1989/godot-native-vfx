// Fase 4: serialização canônica, efeito novo, camadas padrão, fim de cada camada, e a prova de que o
// parser C real aceita o que a página gera (VFX_PARSE_CHECK = executável tests/parse_check, vem do ctest).
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const { spawnSync } = require("node:child_process");
const Paradas = require("../web/paradas.js");
const { serializar, canonico, novoEfeito, camadaPadrao } = require("../web/efeito.js");
const { fimDaCamada, inicioDaCamada, totalDaTimeline, TIPOS_DE_CAMADA } = require("../web/timeline.js");

// A saída canônica de `embaralhado` no teste de serializar: ordem de chaves fixa, 2 espaços.
const SERIALIZADO_ESPERADO = [
  "{",
  '  "id": "p",',
  '  "duration": 30,',
  '  "seed": 7,',
  '  "layers": [',
  "    {",
  '      "type": "particles",',
  '      "start": 2,',
  '      "burst": 30,',
  '      "life": {',
  '        "min": 20,',
  '        "max": 40',
  "      },",
  '      "scale": {',
  '        "min": 0.8,',
  '        "max": 1.2,',
  '        "curve": [[0,1],[1,0]]',
  "      },",
  '      "color": {',
  '        "gradient": [[0,"#fff6c0"],[1,"#ff6a0000"]]',
  "      }",
  "    }",
  "  ]",
  "}",
].join("\n");

test("serializar: ordem de chaves fixa, 2 espaços, listas sem objetos numa linha", () => {
  const embaralhado = {
    seed: 7, id: "p", duration: 30,
    layers: [{
      scale: { max: 1.2, curve: [[0, 1], [1, 0]], min: 0.8 }, life: { max: 40, min: 20 },
      burst: 30, type: "particles", start: 2,
      color: { gradient: [[0, "#fff6c0"], [1, "#ff6a0000"]] },
    }],
  };
  assert.equal(serializar(embaralhado), SERIALIZADO_ESPERADO);
});

test("serializar: mesmo objeto, mesmo texto; ida e volta preserva o objeto", () => {
  const original = JSON.parse(fs.readFileSync(path.join(__dirname, "..", "vfx", "teste.json"), "utf8"));
  const texto = serializar(original);
  assert.deepEqual(JSON.parse(texto), original);
  assert.equal(serializar(JSON.parse(texto)), texto, "idempotente");
  const invertido = JSON.parse(JSON.stringify(original, (k, v) =>
    v && typeof v === "object" && !Array.isArray(v) ? Object.fromEntries(Object.entries(v).reverse()) : v));
  assert.equal(serializar(invertido), texto, "independe da ordem de inserção");
  assert.equal(canonico(JSON.stringify(original)), texto, "canonico ignora a formatação do arquivo");
});

test("serializar: chaves desconhecidas (uniforms) em ordem alfabética, depois das conhecidas", () => {
  const texto = serializar({ type: "shader", uniforms: { u_z: 1, u_a: [1, 2], u_m: 3 }, start: 0, shader: "s" });
  assert.deepEqual(texto.split("\n").map((l) => l.trim()), [
    "{", '"type": "shader",', '"start": 0,', '"shader": "s",', '"uniforms": {',
    '"u_a": [1,2],', '"u_m": 3,', '"u_z": 1', "}", "}",
  ]);
});

test("novoEfeito e camadaPadrao têm os valores combinados", () => {
  assert.deepEqual(novoEfeito("meu"), { id: "meu", duration: 60, seed: 1, layers: [] });
  assert.deepEqual(camadaPadrao("flash", "fx_teste", "onda"),
    { type: "flash", start: 0, color: "#ffffff", intensity: 1, frames: 12 });
  assert.equal(camadaPadrao("flipbook", "fx_teste", "onda").sheet, "fx_teste");
  assert.equal(camadaPadrao("shader", "fx_teste", "onda").shader, "onda");
  assert.equal(camadaPadrao("particles", "fx_teste", "onda").type, "particles");
  assert.equal(camadaPadrao("trail", "fx_teste", "onda").type, "trail");
});

test("serializar: camada trail na ordem fixa (tipo, início, largura, duração, velocidade, gravidade, textura, gradiente)", () => {
  const texto = serializar({ id: "r", duration: 60, seed: 1, layers: [{
    gradient: [[0, "#ffffff"], [1, "#ffffff00"]], texture: "fx_teste", gravity: 240, velocity: { y: -120, x: 180 },
    duration: 40, width: 8, start: 0, type: "trail",
  }] });
  assert.equal(texto, [
    "{", '  "id": "r",', '  "duration": 60,', '  "seed": 1,', '  "layers": [', "    {",
    '      "type": "trail",', '      "start": 0,', '      "width": 8,', '      "duration": 40,',
    '      "velocity": {', '        "x": 180,', '        "y": -120', "      },",
    '      "gravity": 240,', '      "texture": "fx_teste",', '      "gradient": [[0,"#ffffff"],[1,"#ffffff00"]]',
    "    }", "  ]", "}",
  ].join("\n"));
});

test("fimDaCamada: calculado à mão para cada tipo", () => {
  assert.equal(fimDaCamada({ type: "flipbook", start: 2, frames: 8, fps: 10 }, 48), 50); // 2 + 8*60/10
  assert.equal(fimDaCamada({ type: "flipbook", start: 0, frames: 8, fps: 30 }, 48), 16);
  assert.equal(fimDaCamada({ type: "flash", start: 5, frames: 12 }, 48), 17);
  assert.equal(fimDaCamada({ type: "particles", start: 2, burst: 30, life: { min: 20, max: 40 } }, 48), 42);
  assert.equal(fimDaCamada({ type: "particles", start: 2, rate: 5, life: { min: 20, max: 40 } }, 48), 88); // 48 + 40
  assert.equal(fimDaCamada({ type: "shader", start: 10, shader: "s" }, 48), 48);
});

// Fase 6C: one_shot acaba em start + life·(2 − explosiveness); sem one_shot, vai até o fim do efeito.
test("fimDaCamada: end corta a barra (Fase 6G); end além do fim natural não estende", () => {
  assert.equal(fimDaCamada({ type: "flipbook", start: 2, frames: 8, fps: 10, end: 30 }, 48), 30); // natural 50
  assert.equal(fimDaCamada({ type: "flash", start: 5, frames: 12, end: 200 }, 48), 17); // natural 17
  assert.equal(fimDaCamada({ type: "particles", start: 0, burst: 3, life: { min: 100, max: 100 }, end: 20 }, 48), 20);
});

// C-C05: end 0 é estado que o parser recusa (o painel o desfaz); se existir, limita o fim a 0. Ausente não muda nada.
test("fimDaCamada: end 0 limita o fim a 0; end ausente vale o fim natural", () => {
  assert.equal(fimDaCamada({ type: "shader", start: 0, shader: "s", end: 0 }, 60), 0);
  assert.equal(fimDaCamada({ type: "shader", start: 0, shader: "s" }, 60), 60);
});

test("fimDaCamada: particles3d com one_shot acaba na última emissão; sem one_shot, até o fim do efeito", () => {
  assert.equal(fimDaCamada({ type: "particles3d", start: 30, life: 36, one_shot: true, explosiveness: 1 }, 390), 66);
  assert.equal(fimDaCamada({ type: "particles3d", start: 0, life: 40, one_shot: true, explosiveness: 0 }, 390), 80);
  assert.equal(fimDaCamada({ type: "particles3d", start: 5, life: 40, one_shot: false, explosiveness: 0 }, 390), 390);
});

test("trail: a fita segue até o fim do efeito, e o tipo está na lista de camadas da timeline", () => {
  const rastro = { type: "trail", start: 10, width: 8, duration: 40, velocity: { x: 180, y: -120 }, gravity: 240 };
  assert.equal(fimDaCamada(rastro, 48), 48, "com início 10, ainda vai até o fim do efeito");
  assert.equal(fimDaCamada({ type: "trail", width: 8, duration: 40 }, 48), 48, "sem start");
  assert.ok(TIPOS_DE_CAMADA.includes("trail"), "trail no seletor de tipos");
});

test("start ausente vale 0 (padrão do parser), sem NaN", () => {
  assert.equal(inicioDaCamada({ type: "flash", frames: 12 }), 0);
  assert.equal(inicioDaCamada({ type: "flash", start: 5, frames: 12 }), 5);
  assert.equal(fimDaCamada({ type: "flash", frames: 12 }, 48), 12);
  assert.equal(fimDaCamada({ type: "flipbook", frames: 8, fps: 10 }, 48), 48);
  assert.equal(fimDaCamada({ type: "particles", life: { min: 20, max: 40 } }, 48), 40);
  assert.equal(totalDaTimeline({ duration: 10, layers: [{ type: "flash", frames: 12 }] }), 12);
});

// --- o parser C real como juiz ---------------------------------------------------------------------

const dir = fs.mkdtempSync(path.join(os.tmpdir(), "vfx-web-"));
let n = 0;

function parseNoC(texto) {
  const bin = process.env.VFX_PARSE_CHECK;
  assert.ok(bin, "defina VFX_PARSE_CHECK com o executável parse_check (o ctest faz isso)");
  const arquivo = path.join(dir, "e" + n++ + ".json");
  fs.writeFileSync(arquivo, texto);
  const r = spawnSync(bin, [arquivo], { encoding: "utf8" });
  assert.equal(r.error, undefined);
  return r;
}

function efeitoCom(camadas) {
  return Object.assign(novoEfeito("t"), { layers: camadas });
}

test("parser C: recusa o que está errado (o juiz não aceita tudo)", () => {
  assert.notEqual(parseNoC('{"id":"x"}').status, 0);
  assert.notEqual(parseNoC(serializar(efeitoCom([{ type: "flash", start: 0 }]))).status, 0);
  assert.notEqual(parseNoC(serializar(efeitoCom([{ type: "particles", start: 600000, burst: 10, life: { min: 1, max: 600000 } }]))).status, 0);
});

test("parser C: aceita o efeito Novo e uma camada nova de cada tipo", () => {
  const r = parseNoC(serializar(novoEfeito("meu_efeito")));
  assert.equal(r.status, 0, r.stdout);
  const fonte = fs.readFileSync(path.join(__dirname, "..", "src", "vfx_json.c"), "utf8");
  const tiposDoC = Array.from(fonte.matchAll(/strcmp\(type, "([^"]+)"\) == 0/g), (m) => m[1]);
  assert.equal(tiposDoC.length, 8);
  assert.ok(tiposDoC.includes("particles3d") && tiposDoC.includes("trail3d"));
  assert.deepEqual(TIPOS_DE_CAMADA.slice().sort(), tiposDoC.sort());
  for (const tipo of TIPOS_DE_CAMADA) {
    const camada = camadaPadrao(tipo, "fx_teste", "onda_choque");
    const saida = parseNoC(serializar(efeitoCom([camada])));
    assert.equal(saida.status, 0, tipo + ": " + saida.stdout);
  }
  const todas = TIPOS_DE_CAMADA.map((t) => camadaPadrao(t, "fx_teste", "onda_choque"));
  const saida = parseNoC(serializar(efeitoCom(todas)));
  assert.equal(saida.status, 0, saida.stdout);
});

function particulasCom(curva, gradiente) {
  const p = camadaPadrao("particles", "fx_teste", "onda_choque");
  p.scale = { min: 1, max: 1, curve: curva };
  p.color = { gradient: gradiente };
  return efeitoCom([p]);
}

test("parser C: o limite de 16 paradas é o do editor", () => {
  let curva = [[0, 1]];
  let gradiente = [[0, "#ffffff"]];
  for (let k = 1; k < 30; k++) {
    curva = Paradas.adicionar(curva, k / 100, k);
    gradiente = Paradas.adicionar(gradiente, k / 100, "#00ff00" + (k < 16 ? "80" : "ff"));
  }
  assert.equal(curva.length, 16);
  assert.equal(gradiente.length, 16);
  const r = parseNoC(serializar(particulasCom(curva, gradiente)));
  assert.equal(r.status, 0, r.stdout);
  const mais = curva.concat([[0.99, 1]]);
  assert.notEqual(parseNoC(serializar(particulasCom(mais, gradiente))).status, 0, "17 pontos de curva");
  assert.notEqual(parseNoC(serializar(particulasCom(curva, gradiente.concat([[0.99, "#ffffff"]])))).status, 0,
    "17 paradas de gradiente");
});

test("parser C: edições de pontos continuam aceitas", () => {
  let curva = [[0, 1], [1, 0]];
  curva = Paradas.adicionar(curva, 0.5, 2);
  curva = Paradas.mover(curva, 1, 9, 3); // preso antes do último
  curva = Paradas.mover(curva, 0, -9, 1);
  curva = Paradas.remover(curva, 2);
  const r = parseNoC(serializar(particulasCom(curva, [[0, "#ffffff"], [1, "#ffffff00"]])));
  assert.equal(r.status, 0, r.stdout);
});

// Fase 5 (etapa C): camada screen na página. Padrão, ordem das chaves, fim na timeline e o parser C.
test("screen: camada padrão de shake curto, sem shader até escolher um", () => {
  assert.deepEqual(camadaPadrao("screen"), { type: "screen", start: 0, amplitude: 12, decay: 0.3 });
});

test("screen: chaves na ordem fixa (tipo, início, amplitude, decay, shader, uniforms)", () => {
  const tela = { uniforms: { u_intensity: 0.02 }, shader: "aberracao", decay: 0.25, amplitude: 8, start: 10, type: "screen" };
  const linhas = serializar(efeitoCom([tela])).split("\n").map((l) => l.trim());
  assert.deepEqual(linhas.filter((l) => /^"(type|start|amplitude|decay|shader|uniforms)"/.test(l)), [
    '"type": "screen",', '"start": 10,', '"amplitude": 8,', '"decay": 0.25,', '"shader": "aberracao",', '"uniforms": {',
  ]);
});

test("screen: a tela vai até o fim do efeito, e o tipo está na lista de camadas da timeline", () => {
  assert.equal(fimDaCamada({ type: "screen", start: 10, amplitude: 8, decay: 0.25 }, 48), 48, "com início 10, até o fim");
  assert.ok(TIPOS_DE_CAMADA.includes("screen"), "screen no seletor de tipos");
});

test("parser C: tela com shader e uniforms aceita; faixas de amplitude e decay do parser valem", () => {
  const com = Object.assign(camadaPadrao("screen"), { shader: "aberracao", uniforms: { u_intensity: 0.02 } });
  assert.equal(parseNoC(serializar(efeitoCom([com]))).status, 0, "tela com shader");
  assert.equal(parseNoC(serializar(efeitoCom([camadaPadrao("screen")]))).status, 0, "tela só com shake");
  assert.notEqual(parseNoC(serializar(efeitoCom([{ ...com, decay: 1.5 }]))).status, 0, "decay acima de 1");
  assert.notEqual(parseNoC(serializar(efeitoCom([{ ...com, amplitude: 1001 }]))).status, 0, "amplitude acima de 1000");
});

test.after(() => fs.rmSync(dir, { recursive: true, force: true }));
