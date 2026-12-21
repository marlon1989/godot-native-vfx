const test = require("node:test");
const assert = require("node:assert/strict");
const unidades = require("../web/previa.js");

test("qualidade fixa mantém 16:9 independente da densidade da tela", () => {
  for (const [modo, altura] of [["pixel", 360], ["360", 360], ["720", 720], ["1080", 1080], ["ssaa", 720]]) {
    assert.equal(9 * unidades(modo, 1024, 2), altura);
  }
});

test("automático cobre a largura física com limites de 360p e 1080p", () => {
  assert.equal(16 * unidades("auto", 1212, 1), 1216);
  assert.equal(16 * unidades("auto", 720, 2), 1440);
  assert.equal(16 * unidades("auto", 960, 1.25), 1200);
  assert.equal(16 * unidades("auto", 0, 1), 640);
  assert.equal(16 * unidades("auto", 1920, 2), 1920);
});
