const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const { prepararGodot } = require("../web/godot_export_zip.js");
const { importarTscn, classificarShader } = require("../web/godot_import.js");
const { gerarGdshader } = require("../web/godot_export_shader.js");
const { exportarTscn } = require("../web/godot_export.js");

for (const nome of ["bola_de_fogo", "corte_de_espada", "explosao_de_gelo", "portal_arcano"]) {
  test(nome + " empacota as máscaras e preserva a animação ao reimportar", () => {
    const e = require("../vfx/" + nome + "_3d.json");
    const ler = rel => fs.readFileSync(path.join(__dirname, "../sprites", rel));
    const pacote = prepararGodot(e, ler, {});
    const cena = new TextDecoder().decode(pacote.entradas[0].dados);
    const r = importarTscn(cena, e.id);
    assert.equal(e.id, nome + "_3d");
    assert.equal(r.duration, e.duration);
    assert.equal(r.seed, e.seed);
    assert.deepEqual(r.motion, e.motion);
    assert.deepEqual(r.glow, e.glow);
    assert.deepEqual(r.layers.map(c => c.name), e.layers.map(c => c.name));
    e.layers.forEach((c, i) => {
      const m = c.material, l = r.layers[i];
      const arq = m.texture || m.uniforms.PhaseMask;
      assert.ok(pacote.entradas.some(a => a.nome === arq), arq);
      assert.equal(l.material.texture, m.texture);
      assert.equal(l.material.shader, m.shader);
      assert.deepEqual(l.material.uniforms, m.uniforms);
      assert.equal(l.local_coords, Boolean(c.local_coords));
      assert.deepEqual([l.start, l.life, l.one_shot, l.prewarm], [c.start, c.life, c.one_shot, c.prewarm]);
    });
  });
}

test("portal fecha o ciclo com emissores pré-aquecidos e simetria do sigilo", () => {
  const e = require("../vfx/portal_arcano_3d.json");
  for (const c of e.layers) {
    assert.equal(c.one_shot, false);
    assert.equal(c.start, 0);
    assert.equal(c.prewarm, c.life);
    assert.equal(e.duration % c.life, 0);
    if (c.material.uniforms) {
      const setores = c.name === "Sigilo" ? 8 : 1;
      assert.ok(Number.isInteger(c.material.uniforms.Turns * setores));
    }
  }
});

test("a máscara usa a mesma função de fase no GLSL e no Godot", () => {
  const gd = gerarGdshader({ shader: "godot_phase_mask", billboard: "particles" });
  const gl = fs.readFileSync(path.join(__dirname, "../shaders/godot_phase_mask.fs"), "utf8");
  const fn = gl.slice(gl.indexOf("float phaseMaskAlpha"), gl.indexOf("void main")).trim();
  assert.ok(fn.length > 0 && gd.replace(/\r/g, "").includes(fn.replace(/\r/g, "")));
  assert.match(gd, /mask_phase = INSTANCE_CUSTOM\.y/);
  assert.doesNotMatch(gd, /\bTIME\b/);
  assert.throws(() => classificarShader(gd.replaceAll("phaseMaskAlpha", "outra"), "outra"), /incompatível/);
  const e = structuredClone(require("../vfx/corte_de_espada_3d.json"));
  const u = e.layers[0].material.uniforms;
  u.Reveal = [1, 2];
  assert.throws(() => exportarTscn(e), /uniform de máscara/);
  delete u.PhaseMask;
  assert.throws(() => exportarTscn(e), /PhaseMask/);
});
