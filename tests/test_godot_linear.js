// Fase 6H-H1 (importador e câmera): color_space e material.vertex_srgb do importador, a câmera da cena (godot_camera.js),
// as fixtures de tests/fixtures/6g regeneradas pela receita (o texto de cada uma é o serializar do importador, sem LF),
// o texto canônico (round-trip) e a ferramenta tools/godot_ref (Run.gd e Run.tscn). Os arquivos são os reais de sprites/demo.
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const crypto = require("node:crypto");
const { importarTscn } = require("../web/godot_import.js");
const { serializar, canonico, fimDigitado, definirSeguir } = require("../web/efeito.js");

const RAIZ = path.join(__dirname, "..");
const DEMO = path.join(RAIZ, "sprites", "demo");
const ler = (rel) => fs.readFileSync(path.join(DEMO, rel), "utf8");
const lerRes = (res) => ler(res.replace("res://", ""));
const efeito = (rel, id) => importarTscn(ler(rel), id || "teste", lerRes);
const camada = (e, nome) => {
  const c = e.layers.find((l) => l.name === nome);
  assert.ok(c, "camada " + nome + " existe");
  return c;
};

// Os 11 .tscn cujos imports estão em tests/fixtures/6g (9) e os dois de cena com câmera (VFX_AoE e VFX_Projectile).
const ARQUIVOS = [
  "Prefabs/AoE01.tscn", "Prefabs/AoE02.tscn", "Prefabs/vfx_Projectile01_Impact.tscn",
  "Prefabs/vfx_Projectile01_Muzzle.tscn", "Prefabs/vfx_Projectile02_Impact.tscn",
  "Prefabs/vfx_Projectile02_Muzzle.tscn", "Scenes/VFX_AoE.tscn", "Scenes/VFX_Projectile.tscn",
  "Scenes/VFX_Sparks.tscn",
];
const fixturePara = (rel) => "import_" + rel.replace("/", "_").replace(".tscn", ".json");
const idDe = (rel) => path.basename(rel, ".tscn");

// Cenas sintéticas, como em test_godot_import.js: só o necessário para cada regra.
const CENA = (...blocos) => "[gd_scene load_steps=2 format=3]\n\n" + blocos.join("");
const NO = (nome, tipo, pai, linhas) =>
  '[node name="' + nome + '" type="' + tipo + '"' + (pai === undefined ? "" : ' parent="' + pai + '"') +
  "]\n" + (linhas || []).join("\n") + "\n\n";
const SUB = (tipo, id, linhas) => '[sub_resource type="' + tipo + '" id="' + id + '"]\n' + (linhas || []).join("\n") + "\n\n";
const RAIZ_NO = NO("Raiz", "Node3D", undefined, []);
const PARTICULA = (linhas) => NO("P", "GPUParticles3D", ".", linhas || []);
const perto = (a, b) => a.every((v, i) => Math.abs(v - b[i]) <= 1e-5);

test("color_space linear em todo import, inclusive cena sem camadas", () => {
  for (const rel of ARQUIVOS) {
    assert.equal(efeito(rel, idDe(rel)).color_space, "linear", rel);
  }
  assert.equal(importarTscn(CENA(RAIZ_NO), "vazio", lerRes).color_space, "linear");
});

test("vertex_srgb: true só com vertex_color_is_srgb em StandardMaterial3D; ausente sem o flag e em ShaderMaterial", () => {
  const com = importarTscn(CENA(SUB("StandardMaterial3D", "S", ["vertex_color_is_srgb = true"]), RAIZ_NO,
    PARTICULA(['material_override = SubResource("S")'])), "d");
  assert.equal(camada(com, "P").material.vertex_srgb, true);
  const sem = importarTscn(CENA(SUB("StandardMaterial3D", "S", []), RAIZ_NO,
    PARTICULA(['material_override = SubResource("S")'])), "d");
  assert.equal("vertex_srgb" in camada(sem, "P").material, false);
  const demo = efeito("Prefabs/AoE01.tscn", "AoE01");
  const comFlag = demo.layers.filter((l) => l.material && l.material.vertex_srgb === true);
  assert.ok(comFlag.length > 0, "AoE01 tem camadas com vertex_srgb true");
  for (const l of demo.layers) {
    if (l.material && l.material.shader) assert.equal("vertex_srgb" in l.material, false, l.name + " (ShaderMaterial)");
  }
});

// Câmera: a escolha (última current, senão a primeira), o eixo (coluna 2 negada), o alvo a 15 m e o fov.
test("câmera da VFX_AoE e VFX_Projectile (current, fov 50): posição e alvo do contrato", () => {
  for (const rel of ["Scenes/VFX_AoE.tscn", "Scenes/VFX_Projectile.tscn"]) {
    const cam = efeito(rel, idDe(rel)).camera;
    assert.ok(cam, rel + " tem camera");
    assert.ok(perto(cam.position, [-8.97652, 8.79728, 11.4697]), rel + " position " + cam.position);
    assert.ok(perto(cam.target, [-1.48159, 1.98743, 0.4039]), rel + " target " + cam.target);
    assert.equal(cam.fov, 50);
  }
});

test("câmera da VFX_Sparks (única, sem current nem fov): fov padrão 75 e alvo do contrato", () => {
  const cam = efeito("Scenes/VFX_Sparks.tscn", "VFX_Sparks").camera;
  assert.ok(perto(cam.position, [0, 2.72096, 3.90772]), "position " + cam.position);
  assert.ok(perto(cam.target, [0, -2.34286, -10.21169]), "target " + cam.target);
  assert.equal(cam.fov, 75);
});

test("prefab sem Camera3D não tem campo camera", () => {
  assert.equal("camera" in efeito("Prefabs/AoE01.tscn", "AoE01"), false);
});

test("câmera: a última com current vence; sem nenhuma, vale a primeira do arquivo", () => {
  const cam = (nome, atual) => NO(nome, "Camera3D", ".", ["transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, " +
    (nome === "A" ? "1" : "2") + ", 0, 0)", atual ? "current = true" : "", "fov = 40"].filter(Boolean));
  const dois = importarTscn(CENA(RAIZ_NO, cam("A", true), cam("B", true)), "d");
  assert.equal(dois.camera.position[0], 2, "última current (B) vence");
  const nenhuma = importarTscn(CENA(RAIZ_NO, cam("A", false), cam("B", false)), "d");
  assert.equal(nenhuma.camera.position[0], 1, "sem current, a primeira (A)");
});

test("câmera sob pai transladado: a posição é a do mundo (composta com o pai)", () => {
  const e = importarTscn(CENA(
    NO("Pai", "Node3D", ".", ["transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 1, 2, 3)"]),
    NO("Cam", "Camera3D", "Pai", ["transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 5)", "current = true"])), "d");
  assert.ok(perto(e.camera.position, [1, 2, 8]), "position " + e.camera.position);
  assert.ok(perto(e.camera.target, [1, 2, -7]), "target " + e.camera.target);
});

// Campos que o runtime não representa: erro explícito, nunca câmera torta em silêncio.
test("câmera com projeção, keep_aspect ou rolagem não portados: erro com o nome da câmera", () => {
  const cam = (linhas) => CENA(RAIZ_NO, NO("Cam", "Camera3D", ".", linhas));
  assert.throws(() => importarTscn(cam(["projection = 1", "current = true"]), "d", lerRes), /Camera3D Cam/);
  assert.throws(() => importarTscn(cam(["keep_aspect = 0", "current = true"]), "d", lerRes), /Camera3D Cam/);
  assert.throws(() => importarTscn(cam(["transform = Transform3D(1, 0, 0, 0.5, 1, 0, 0, 0, 1, 0, 0, 0)", "current = true"]), "d", lerRes), /Camera3D Cam/);
});

// Fixtures: a receita (importarTscn + serializar, sem LF extra) reproduz cada arquivo de tests/fixtures/6g byte a byte.
test("fixtures 6g regeneradas: cada uma é o serializar do importador novo", () => {
  for (const rel of ARQUIVOS) {
    const arq = path.join(RAIZ, "tests", "fixtures", "6g", fixturePara(rel));
    const texto = serializar(efeito(rel, idDe(rel)));
    assert.equal(fs.readFileSync(arq, "utf8"), texto, fixturePara(rel) + " difere da receita");
    assert.equal(JSON.parse(texto).color_space, "linear", fixturePara(rel) + " sem color_space linear");
  }
});

// Texto canônico: o arquivo de cada fixture é o que canonico() devolve (ordem de chaves fixa, color_space depois de seed).
test("round-trip: canonico(texto) === texto nas fixtures 6g regeneradas, e serializar(parse) é estável", () => {
  for (const rel of ARQUIVOS) {
    const texto = fs.readFileSync(path.join(RAIZ, "tests", "fixtures", "6g", fixturePara(rel)), "utf8");
    assert.equal(canonico(texto), texto, fixturePara(rel) + " não é canônico");
    assert.equal(serializar(JSON.parse(texto)), texto, fixturePara(rel) + " não é estável");
  }
});

// T-H1-J5: editar uma camada pelas funções do editor e serializar mantém color_space e camera do efeito original.
test("editar uma camada do Sparks (fim e seguir) e serializar: color_space e camera iguais aos originais", () => {
  const original = JSON.parse(fs.readFileSync(path.join(RAIZ, "tests", "fixtures", "6g", "import_Scenes_VFX_Sparks.json"), "utf8"));
  const e = JSON.parse(JSON.stringify(original));
  fimDigitado(e.layers[0], "30");
  definirSeguir(e.layers[0], false);
  const de = JSON.parse(serializar(e));
  assert.equal(de.layers[0].end, 30, "a edição de fim entrou");
  assert.equal(de.layers[0].follow, false, "a edição de seguir entrou");
  assert.equal(de.color_space, "linear", "color_space preservado");
  assert.deepStrictEqual(de.camera, original.camera, "camera preservada");
});

// Ferramenta de referência: a cópia do demo que roda a cena no Godot. O hash é o do arquivo com a linha "# Uso:".
test("tools/godot_ref: Run.gd e Run.tscn existem; Run.gd tem a linha de uso e play_particles", () => {
  const gd = path.join(RAIZ, "tools", "godot_ref", "Run.gd");
  const tscn = path.join(RAIZ, "tools", "godot_ref", "Run.tscn");
  assert.ok(fs.existsSync(tscn), "Run.tscn existe");
  const texto = fs.readFileSync(gd, "utf8");
  assert.ok(texto.startsWith("# Uso: "), "primeira linha é a instrução de uso");
  assert.ok(texto.includes("play_particles"), "Run.gd liga play_particles");
  assert.equal(crypto.createHash("sha256").update(fs.readFileSync(gd)).digest("hex"),
    "86eb7e557abfbfdb7eb8bf25ff95b4ff783756a8ac52783e566d04ffb434441c");
  assert.equal(crypto.createHash("sha256").update(fs.readFileSync(tscn)).digest("hex"),
    "554e142c17121332ac05fd9b841e701f3ab7bc2427733383c94eded652be73f5");
});
