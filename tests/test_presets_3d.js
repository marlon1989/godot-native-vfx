const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const { prepararGodot } = require("../web/godot_export_zip.js");
const { importarTscn, classificarShader } = require("../web/godot_import.js");
const { gerarGdshader } = require("../web/godot_export_shader.js");
const { exportarTscn } = require("../web/godot_export.js");
const { curvaEm } = require("../web/curva.js");

for (const nome of ["fogos_artificio", "impacto_brilho", "cura_verde", "bola_de_fogo", "corte_de_espada", "explosao_de_gelo", "portal_arcano"]) {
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
      const arq = m.texture || m.uniforms.PhaseMask || m.uniforms.IceTex;
      if (c.draw.mesh !== "quad") assert.ok(pacote.entradas.some(a => a.nome === c.draw.mesh), c.draw.mesh);
      assert.ok(pacote.entradas.some(a => a.nome === arq), arq);
      assert.equal(l.material.texture, m.texture);
      assert.equal(l.material.shader, m.shader);
      assert.deepEqual(l.material.uniforms, m.uniforms);
      assert.equal(l.material.billboard, m.billboard);
      assert.deepEqual(l.transform, c.transform);
      assert.equal(l.local_coords, Boolean(c.local_coords));
      assert.deepEqual([l.start, l.life, l.one_shot, l.prewarm], [c.start, c.life, c.one_shot, c.prewarm]);
    });
  });
}

function conferirCurva(nome, original, reimportada) {
  for (const [t] of [...original, ...reimportada]) {
    const erro = Math.abs(curvaEm(original, t) - curvaEm(reimportada, t));
    assert.ok(erro <= 1 / 255, nome + " em " + t + ", erro " + erro);
  }
}

function conferirDisparo(e, r) {
  const porNome = Object.fromEntries(r.layers.map(c => [c.name, c]));
  for (const c of e.layers) {
    const l = porNome[c.name];
    assert.equal(l.one_shot, true, c.name);
    assert.equal(l.amount, c.amount);
    assert.equal(l.align_y, Boolean(c.align_y));
    assert.equal(l.explosiveness, c.explosiveness);
    const ultimaEmissao = Math.ceil(l.life * (1 - l.explosiveness));
    assert.ok(l.start + ultimaEmissao + l.life < r.duration, c.name);
    assert.deepEqual(l.draw, c.draw);
    assert.deepEqual([l.scale.min, l.scale.max], [c.scale.min, c.scale.max]);
    assert.deepEqual(l.gravity, c.gravity);
    if (c.speed) assert.deepEqual(l.speed, c.speed);
    if (c.damping) assert.deepEqual(l.damping, c.damping);
    assert.deepEqual(l.color, c.color);
    assert.deepEqual(l.color_ramp, c.color_ramp);
    if (c.scale.curve_xyz) {
      c.scale.curve_xyz.forEach((curva, i) => conferirCurva(c.name, curva, l.scale.curve_xyz[i]));
    } else if (c.scale.curve) {
      conferirCurva(c.name, c.scale.curve, l.scale.curve);
    } else {
      assert.deepEqual(l.scale, c.scale, c.name);
    }
    if (c.alpha_curve) conferirCurva(c.name, c.alpha_curve, l.alpha_curve);
  }
  return porNome;
}

test("fogos reimportados alcançam os dois estouros e se apagam antes do próximo disparo", () => {
  const e = require("../vfx/fogos_artificio_3d.json");
  const r = importarTscn(exportarTscn(e), e.id);
  const p = conferirDisparo(e, r);
  assert.equal(r.duration, 90);
  for (const [foguete, clarao, buque, riscos] of [
    [p.Foguete, p.Clarao, p.BuqueOuro, p.RiscosOuro],
    [p.FogueteNeon, p.ClaraoNeon, p.EstalosNeon, p.RiscosNeon],
  ]) {
    const n = clarao.start - foguete.start;
    assert.ok(n > 0 && n < foguete.life);
    assert.equal(foguete.spread, 0);
    assert.deepEqual(foguete.direction, [0, 1, 0]);
    assert.equal(foguete.speed.min, foguete.speed.max);
    const pos = foguete.transform.slice(9);
    let velocidade = foguete.speed.min;
    for (let quadro = 0; quadro < n; quadro++) {
      velocidade += foguete.gravity[1] / 60;
      pos[1] += velocidade / 60;
    }
    assert.ok(Math.hypot(...pos.map((x, i) => x - clarao.transform[9 + i])) < 0.01);
    assert.deepEqual(buque.transform, clarao.transform);
    assert.deepEqual(riscos.transform, clarao.transform);
    assert.equal(riscos.align_y, true);
    assert.equal(riscos.material.billboard, "none");
    assert.equal(riscos.scale.curve_xyz.length, 3);
  }
});

test("impacto preserva o contraste, as curvas e a dissipação antes do próximo disparo", () => {
  const e = require("../vfx/impacto_brilho_3d.json");
  const r = importarTscn(exportarTscn(e), e.id);
  const porNome = conferirDisparo(e, r);
  assert.equal(r.duration, 60);
  assert.equal(porNome.MarcaEscura.material.blend, "mix");
  assert.equal(porNome.MarcaQuente.material.blend, "add");
  assert.ok(porNome.MarcaEscura.material.priority < porNome.MarcaQuente.material.priority);
  assert.ok(porNome.Clarao.life < porNome.OndaChoque.life);
  assert.ok(porNome.OndaChoque.life < porNome.Brasas.life);
});

test("bola de fogo mantém o núcleo em voo e deixa o rastro no espaço global", () => {
  const e = require("../vfx/bola_de_fogo_3d.json");
  const r = importarTscn(exportarTscn(e), e.id);
  const p = conferirDisparo(e, r);
  assert.equal(r.duration, 72);
  assert.deepEqual(r.motion.velocity, [10, 0, 0]);
  for (const c of r.layers) {
    assert.equal(c.follow, true, c.name);
    assert.deepEqual(c.transform, p.Nucleo.transform, c.name);
  }
  for (const c of [p.Nucleo, p.Manto, p.Coroa, p.Incandescencia, p.Frente]) {
    assert.equal(c.local_coords, true, c.name);
    assert.equal(c.life, p.Nucleo.life, c.name);
    assert.equal(c.start, 0, c.name);
  }
  assert.equal(p.Manto.material.blend, "mix");
  assert.ok(p.Manto.material.priority < p.Nucleo.material.priority);
  assert.deepEqual(p.Manto.scale, p.Nucleo.scale);
  assert.equal(p.Manto.material.uniforms.Turns, p.Nucleo.material.uniforms.Turns);
  assert.ok(p.Coroa.material.uniforms.Turns * p.Nucleo.material.uniforms.Turns < 0);
  assert.equal(p.Frente.material.billboard, "none");
  assert.equal(p.Chamas.start, 5);
  for (const c of [p.Chamas, p.Fumaca, p.Fagulhas, p.Brasas]) {
    assert.equal(c.local_coords, false, c.name);
    assert.deepEqual(c.direction, [-1, 0, 0], c.name);
    assert.ok(c.gravity[1] > 0, c.name);
  }
});

test("corte mantém o reflexo no plano da lâmina e as fagulhas na direção do movimento", () => {
  const e = require("../vfx/corte_de_espada_3d.json");
  const r = importarTscn(exportarTscn(e), e.id);
  const p = conferirDisparo(e, r);
  assert.equal(r.duration, 38);
  for (const c of [p.Lamina, p.Rastro, p.Sombra, p.Fios, p.Reflexo]) {
    assert.equal(c.material.shader, "godot_phase_mask", c.name);
    assert.equal(c.material.billboard, "none", c.name);
    assert.equal(c.local_coords, true, c.name);
    assert.deepEqual(c.transform, p.Lamina.transform, c.name);
    assert.deepEqual(c.draw, p.Lamina.draw, c.name);
  }
  const giro = c => c.material.uniforms.Turns / c.life;
  assert.equal(p.Lamina.material.uniforms.Reveal * p.Lamina.life, 6);
  assert.equal(giro(p.Lamina), giro(p.Rastro));
  assert.equal(giro(p.Sombra), giro(p.Rastro));
  assert.equal(p.Sombra.material.blend, "mix");
  assert.ok(p.Sombra.material.priority < p.Rastro.material.priority);
  assert.ok(p.Reflexo.start > 0 && p.Reflexo.start + p.Reflexo.life <= p.Lamina.life);
  assert.ok(giro(p.Reflexo) > giro(p.Lamina));
  assert.ok(p.Lamina.life < p.Rastro.life && p.Rastro.life < p.Fios.life);
  for (const c of [p.Fagulhas, p.Lascas]) {
    assert.equal(c.align_y, true, c.name);
    assert.equal(c.material.billboard, "none", c.name);
    assert.ok(c.gravity[1] < 0 && c.speed.min > 0, c.name);
  }
});

test("gelo preserva a malha, a fratura e a queda dos fragmentos depois do clarão", () => {
  const e = require("../vfx/explosao_de_gelo_3d.json");
  const r = importarTscn(exportarTscn(e), e.id);
  const p = conferirDisparo(e, r);
  assert.equal(r.duration, 60);
  const c = p.Cristais;
  assert.equal(c.draw.mesh, "presets/ice_burst.obj");
  assert.equal(c.material.shader, "godot_ice");
  assert.equal(c.material.cull, "back");
  assert.equal(c.material.blend, "mix");
  assert.equal(c.material.billboard, "none");
  assert.ok(p.Nevoa.material.priority < c.material.priority);
  assert.ok(c.material.priority < p.Estilhacos.material.priority);
  const fratura = c.start + c.life * c.material.uniforms.BreakStart;
  assert.ok(p.Estilhacos.start < fratura && fratura < p.OndaFria.life);
  assert.ok(p.OndaFria.life < c.life && c.life < p.Estilhacos.life);
  assert.equal(p.Agulhas.align_y, true);
  assert.ok(p.Agulhas.speed.min > p.Estilhacos.speed.max);
  assert.ok(p.Estilhacos.gravity[1] < p.Neve.gravity[1] && p.Neve.gravity[1] < 0);
});

test("gelo usa a mesma fratura por idade no GLSL e no Godot", () => {
  const e = structuredClone(require("../vfx/explosao_de_gelo_3d.json"));
  const m = e.layers.find(c => c.name === "Cristais").material;
  const gd = gerarGdshader(m);
  const gl = fs.readFileSync(path.join(__dirname, "../shaders/godot_ice.fs"), "utf8");
  const fn = gl.slice(gl.indexOf("vec4 iceFacet"), gl.indexOf("void main")).trim();
  assert.ok(fn.length > 0 && gd.replaceAll("\r", "").includes(fn.replaceAll("\r", "")));
  assert.match(gd, /ice_phase = INSTANCE_CUSTOM\.y/);
  assert.doesNotMatch(gd, /\bTIME\b/);
  assert.throws(() => classificarShader(gd.replaceAll("iceFacet", "outra"), "outra"), /incompatível/);
  const { IceTex } = m.uniforms;
  m.uniforms = { IceTex };
  const r = importarTscn(exportarTscn(e), e.id);
  assert.deepEqual(r.layers.find(c => c.name === "Cristais").material.uniforms, { IceTex, BreakStart: 0, EdgeGlow: 0 });
  m.uniforms.EdgeGlow = [1, 2];
  assert.throws(() => exportarTscn(e), /uniform de gelo/);
  m.uniforms = {};
  assert.throws(() => exportarTscn(e), /IceTex/);
});

for (const nome of ["cura_verde", "portal_arcano"]) {
  test(nome + " fecha o ciclo dos emissores e das máscaras rotativas", () => {
    const e = require("../vfx/" + nome + "_3d.json");
    const setores = {
      "presets/heal_arcs.png": 4,
      "presets/portal_depth.png": 8,
      "presets/portal_seal.png": 8,
      "presets/portal_gems.png": 8,
    };
    for (const c of e.layers) {
      assert.equal(c.one_shot, false, c.name);
      assert.equal(c.start, 0, c.name);
      assert.equal(c.prewarm, c.life, c.name);
      assert.equal(e.duration % c.life, 0, c.name);
      if (c.material.shader === "godot_phase_mask") {
        const {Turns, PhaseMask} = c.material.uniforms;
        const alfa = c.alpha_curve ? curvaEm(c.alpha_curve, 0) : 1;
        if (c.alpha_curve) assert.equal(curvaEm(c.alpha_curve, 1), alfa, c.name);
        if (alfa > 0) assert.ok(Number.isInteger(Turns * (setores[PhaseMask] || 1)), c.name);
      }
    }
  });
}

test("portal reimportado mantém as gemas no selo e as correntes na malha côncava", () => {
  const e = require("../vfx/portal_arcano_3d.json");
  const r = importarTscn(exportarTscn(e), e.id);
  const p = Object.fromEntries(r.layers.map(c => [c.name, c]));
  assert.equal(r.duration, 120);
  assert.equal(p.Abismo.material.blend, "mix");
  for (const c of e.layers) {
    if (c.alpha_curve) conferirCurva(c.name, c.alpha_curve, p[c.name].alpha_curve);
    if (c.scale.curve) conferirCurva(c.name, c.scale.curve, p[c.name].scale.curve);
  }
  const voltas = c => c.material.uniforms.Turns;
  for (const c of [p.Abismo, p.Vortice, p.Espiral, p.Sigilo, p.Gemas]) {
    assert.equal(c.material.billboard, "none", c.name);
    assert.equal(c.local_coords, true, c.name);
    assert.equal(c.life, r.duration, c.name);
    assert.deepEqual(c.transform, p.Abismo.transform, c.name);
    assert.deepEqual(c.scale, p.Abismo.scale, c.name);
    if (c !== p.Abismo) assert.ok(c.material.priority > p.Abismo.material.priority, c.name);
  }
  for (const c of [p.Abismo, p.Vortice, p.Espiral]) {
    assert.equal(c.draw.mesh, "presets/portal.obj", c.name);
  }
  assert.equal(voltas(p.Abismo), 0.25);
  assert.equal(voltas(p.Sigilo), voltas(p.Abismo));
  assert.equal(voltas(p.Gemas), voltas(p.Sigilo));
  assert.ok(voltas(p.Vortice) > 0 && voltas(p.Espiral) < 0);
});

test("as estrelas recuam e desaparecem antes de reiniciar a travessia", () => {
  const e = require("../vfx/portal_arcano_3d.json");
  const r = importarTscn(exportarTscn(e), e.id);
  const c = r.layers.find(c => c.name === "Travessia");
  assert.equal(c.amount, 2);
  assert.equal(c.life, r.duration);
  assert.equal(c.material.billboard, "none");
  assert.deepEqual(c.direction, [0, 0, -1]);
  assert.ok(c.speed.min > 0 && c.speed.min === c.speed.max);
  assert.ok(curvaEm(c.scale.curve, 0) > curvaEm(c.scale.curve, 1));
  assert.equal(curvaEm(c.alpha_curve, 0), 0);
  assert.equal(curvaEm(c.alpha_curve, 1), 0);
  assert.ok(curvaEm(c.alpha_curve, 0.5) > 0);
});

test("cura mantém arcos em sentidos opostos no plano do chão", () => {
  const e = require("../vfx/cura_verde_3d.json");
  const arcos = e.layers.filter(c => c.material.shader === "godot_phase_mask");
  assert.equal(arcos.length, 2);
  assert.ok(arcos[0].material.uniforms.Turns * arcos[1].material.uniforms.Turns < 0);
  for (const c of arcos) {
    assert.equal(c.material.billboard, "none");
    assert.deepEqual(c.transform.slice(3, 6), [0, 0, 1]);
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
