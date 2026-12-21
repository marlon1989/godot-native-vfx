const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const { prepararGodot } = require("../web/godot_export_zip.js");
const { importarTscn } = require("../web/godot_import.js");

function carregar(nome) {
  return require("../vfx/" + nome + "_3d.json");
}

function reimportar(e) {
  const ler = rel => fs.readFileSync(path.join(__dirname, "../sprites", rel));
  const pacote = prepararGodot(e, ler, {});
  const cena = new TextDecoder().decode(pacote.entradas[0].dados);
  const assets = new Set(pacote.entradas.slice(1).map(a => a.nome));
  assert.doesNotMatch(cena, /res:\/\/(demo|Textures|Models)\//);
  for (const [, arquivo] of cena.matchAll(/path="res:\/\/([^"]+)"/g)) {
    assert.match(arquivo, /^presets\//);
    assert.ok(assets.has(arquivo), arquivo);
  }
  return importarTscn(cena, e.id);
}

const nomes = [
  "area_arcana", "area_de_fogo", "projetil_solar", "projetil_eletrico", "impacto_solar",
  "impacto_eletrico", "disparo_solar", "disparo_eletrico", "faiscas_continuas", "faiscas_rajada",
];

for (const nome of nomes) {
  test(nome + " usa recursos públicos e mantém camadas e tempos na reimportação", () => {
    const e = carregar(nome), r = reimportar(e);
    assert.equal(e.id, nome + "_3d");
    assert.equal(e.color_space, "linear");
    for (const k of ["duration", "seed", "motion", "glow", "floor"]) assert.deepEqual(r[k], e[k]);
    assert.equal(r.layers.length, e.layers.length);
    e.layers.forEach((c, i) => {
      const l = r.layers[i];
      for (const k of ["type", "name", "transform", "start", "end", "life", "prewarm", "follow"]) {
        assert.deepEqual(l[k], c[k], c.name + "." + k);
      }
      if (c.type === "trail3d") assert.deepEqual(l, c);
      else {
        assert.deepEqual(l.draw, c.draw);
        assert.deepEqual(l.material, c.material);
        assert.deepEqual(l.color, c.color);
        assert.equal(l.amount, c.amount);
      }
    });
  });
}

test("a coluna converge antes da cúpula e da onda de chão", () => {
  for (const nome of ["area_arcana", "area_de_fogo"]) {
    const p = Object.fromEntries(carregar(nome).layers.map(c => [c.name, c]));
    assert.equal(p.Coluna.start, 0);
    assert.equal(p.Coluna.scale.curve_xyz[0].at(-1)[1], 0);
    assert.equal(p.Estrela.start, 30);
    assert.equal(p.Cupula.start, 33);
    assert.equal(p.Onda.start, p.Cupula.start);
    assert.equal(p.Orbitas.amount, 5);
    assert.equal(p.Cupula.material.billboard, "none");
    if (nome === "area_de_fogo") {
      assert.equal(p.Fogo.start, p.Cupula.start);
      assert.ok(p.Fumaca.life > p.Fogo.life);
    }
  }
});

for (const variante of ["solar", "eletrico"]) {
  test("projétil " + variante + " liga o disparo à marca fixa no fim do voo", () => {
    const e = reimportar(carregar("projetil_" + variante));
    const p = Object.fromEntries(e.layers.map(c => [c.name, c]));
    const fim = p.ImpactoClarao.start;
    const pos = e.motion.velocity.map((v, i) => p.Casca.transform[9 + i] + v * fim / 60);
    assert.deepEqual(p.ImpactoClarao.transform.slice(9), pos);
    assert.ok(p.Casca.local_coords);
    for (const c of [p.Casca, p.Nucleo, p.Rastro, p.RastroEscuro]) {
      assert.equal(c.follow, true);
      assert.equal(c.end, fim);
    }
    for (const fase of ["Disparo", "Impacto"]) {
      const isolado = carregar(fase.toLowerCase() + "_" + variante);
      for (const c of isolado.layers) {
        const l = p[fase + c.name];
        assert.equal(l.follow, false);
        assert.equal(l.start, c.start + (fase === "Impacto" ? fim : 0));
        assert.equal(l.life, c.life);
      }
    }
  });
}

test("faíscas se orientam pela velocidade e distinguem fluxo de rajada", () => {
  for (const [nome, explosao] of [["faiscas_continuas", 0], ["faiscas_rajada", 1]]) {
    const e = reimportar(carregar(nome)), c = e.layers[0];
    assert.equal(c.explosiveness, explosao);
    assert.equal(c.align_y, true);
    assert.equal(c.scale.curve_xyz.length, 3);
    assert.equal(c.prewarm, c.life);
    assert.equal(e.duration % c.life, 0);
    assert.ok(c.collision.bounce > 0 && e.floor < c.transform[10]);
  }
});
