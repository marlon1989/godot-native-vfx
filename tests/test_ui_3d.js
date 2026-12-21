"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const vm = require("node:vm");
const { spawnSync } = require("node:child_process");

const WEB = path.join(__dirname, "..", "web");
const TEXTURA = "demo/Textures/Circle02.png";
const SCRIPTS = new Set(["efeito.js", "paradas.js", "curva.js", "gradiente.js", "edicao_viva.js",
  "historico.js", "fila.js", "abertura.js", "app.js", "app_entrada.js", "painel3d.js", "painel.js", "painel_uniforms.js"]);
const CANVAS = { fillRect() {}, beginPath() {}, lineTo() {}, stroke() {}, arc() {}, fill() {} };

class No {
  constructor(tag, doc) {
    this.doc = doc;
    this.tagName = tag.toUpperCase();
    this.children = [];
    this.dataset = {};
    this.style = {};
    this.classList = new Set();
    this.classList.remove = this.classList.delete;
  }
  set value(v) { this.valor = String(v); }
  get value() { return this.valor ?? ""; }
  get lastChild() { return this.children.at(-1); }
  get options() { return this.children; }
  set innerHTML(_) { this.children = []; }
  append(...nos) {
    for (const n of nos) {
      if (typeof n === "string") continue;
      n.parent = this;
      this.children.push(n);
    }
  }
  appendChild(no) { this.append(no); return no; }
  contains(n) { return this === n || this.children.some((f) => f.contains(n)); }
  matches(s) {
    if (s === "[data-campo]") return this.dataset.campo !== undefined;
    if (s === "[data-foco-campo]") return this.dataset.focoCampo !== undefined;
    if (s === ".erro-campo") return this.classList.has("erro-campo");
    return this.tagName === s.toUpperCase();
  }
  querySelectorAll(s) {
    return this.children.flatMap((n) => [...(n.matches(s) ? [n] : []), ...n.querySelectorAll(s)]);
  }
  closest(s) { return this.matches(s) ? this : this.parent?.closest(s); }
  focus() { this.doc.activeElement = this; }
  setAttribute(k, v) { this[k] = v; }
  removeAttribute(k) { delete this[k]; }
  addEventListener() {}
  removeEventListener() {}
  getContext() { return CANVAS; }
  setPointerCapture() {}
  getBoundingClientRect() { return { left: 0, top: 0, width: this.width, height: this.height }; }
}

function sistemaDeArquivos() {
  const diretorios = {
    "/sprites": [".", "..", "teste.png", "demo", "ignorar.PNG"],
    "/sprites/demo": [".", "..", "Textures"],
    "/sprites/demo/Textures": [".", "..", "Circle02.png", "ignore.txt", "a..b.png", "x".repeat(64) + ".png"],
  };
  return {
    readdir(p) { assert.ok(Object.hasOwn(diretorios, p), p); return diretorios[p]; },
    stat(p) { return { mode: Object.hasOwn(diretorios, p) ? 0o40000 : 0o100000 }; },
    isDir(modo) { return modo === 0o40000; },
  };
}

function criarContexto() {
  const nos = {}, doc = {
    createElement: (tag) => new No(tag, doc),
    getElementById: (id) => (nos[id] ||= new No("div", doc)),
    querySelectorAll: (s) => nos.campos.querySelectorAll(s.replace(/^#campos /, "")),
    addEventListener() {},
  };
  return vm.createContext({
    document: doc, window: {}, EventSource: class {}, TextEncoder,
    Option: function (t, v) { return Object.assign(doc.createElement("option"), { textContent: t, value: v }); },
    setTimeout: () => 1, clearTimeout() {},
    Module: { FS: sistemaDeArquivos(), ccall(nome) {
      if (nome === "vfx_shader_uniforms_json") return JSON.stringify([
        { name: "WaveWidth", type: "float", min: 0, max: 0.06 },
        { name: "GridScroll", type: "float", min: -4, max: 4 },
      ]);
      if (nome === "vfx_set_uniform") return;
      if (nome === "vfx_schema_json") return "{}";
      if (nome === "vfx_last_error") return "";
      assert.equal(nome, "vfx_load_json");
      return 0;
    } },
    elemento: (tag, classe, texto) => Object.assign(doc.createElement(tag), { className: classe, textContent: texto }),
    selecaoValida: (i) => i, montarTimeline() {},
  });
}

async function editor(tipo, inicial = {}) {
  const ctx = criarContexto(), shell = fs.readFileSync(path.join(WEB, "shell.html"), "utf8");
  for (const [, nome] of shell.matchAll(/<script src="([^"]+)"><\/script>/g)) {
    if (SCRIPTS.has(nome)) vm.runInContext(fs.readFileSync(path.join(WEB, nome), "utf8"), ctx, { filename: nome });
  }
  Object.assign(ctx, {
    carregarShaders: async () => {}, buscarJson: async () => [],
    listarEfeitos: async () => [], montarImportar() {}, acompanharQuadro() {},
  });
  await ctx.iniciar();
  ctx.efeito = ctx.novoEfeito("ui_3d");
  ctx.efeito.layers.push(Object.assign(ctx.camadaPadrao(tipo), inicial));
  ctx.selecionada = 0;
  ctx.remontarPainel();
  return ctx;
}

function validar(ctx) {
  const bin = process.env.VFX_PARSE_CHECK;
  assert.ok(bin, "defina VFX_PARSE_CHECK com o executável parse_check (o CTest faz isso)");
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), "vfx-ui-3d-"));
  const arquivo = path.join(dir, "efeito.json"), texto = ctx.serializar(ctx.efeito);
  try {
    fs.writeFileSync(arquivo, texto);
    const r = spawnSync(bin, [arquivo], { encoding: "utf8" });
    if (r.error) throw r.error;
    assert.equal(r.status, 0, r.stdout + r.stderr);
    return JSON.parse(texto).layers[0];
  } finally {
    if (fs.existsSync(arquivo)) fs.unlinkSync(arquivo);
    fs.rmdirSync(dir);
  }
}

const camadaSalva = (ctx) => JSON.parse(ctx.serializar(ctx.efeito)).layers[0];
const secao = (ctx) => ctx.document.getElementById("campos").querySelectorAll("details")[0];

function controle(ctx, nome) {
  const rotulo = secao(ctx).querySelectorAll("[data-campo]").find((n) => n.dataset.campo === nome);
  assert.ok(rotulo, nome);
  return rotulo.lastChild;
}

function mudar(ctx, nome, valor) {
  const n = controle(ctx, nome);
  if (n.type === "checkbox") n.checked = valor;
  else n.value = valor;
  n.onchange();
  return ctx.filaDeEdicoes;
}

function adicionar(ctx, nome) {
  const b = secao(ctx).querySelectorAll("button").find((n) => n.textContent === "adicionar " + nome);
  assert.ok(b, nome);
  b.onclick();
  return ctx.filaDeEdicoes;
}

function grafico(ctx, nome) {
  const titulo = secao(ctx).querySelectorAll("[data-campo]").find((n) => n.dataset.campo === nome);
  return titulo.parent.querySelectorAll("canvas")[0];
}

async function inserir(ctx, nome, x, y) {
  const cv = grafico(ctx, nome), evento = { button: 0, pointerId: 1, clientX: x, clientY: y };
  cv.onpointerdown(evento);
  cv.onpointerup(evento);
  await ctx.filaDeEdicoes;
}

test("material de escudo edita apenas os uniforms 3D e respeita o período inteiro", async () => {
  const material = { shader: "godot_shield", uniforms: { WaveWidth: 0.012, GridScroll: 1 } };
  const ctx = await editor("particles3d", { material });
  const width = controle(ctx, "WaveWidth").lastChild;
  assert.equal(+width.value, 0.012);
  width.value = 0.025;
  width.onchange();
  const scroll = controle(ctx, "GridScroll").lastChild;
  scroll.value = -1.8;
  scroll.onchange();
  const salva = validar(ctx);
  assert.deepEqual(salva.material.uniforms, { WaveWidth: 0.025, GridScroll: -2 });
  assert.equal(salva.uniforms, undefined);
});

async function editarCampos(ctx, campos) {
  for (const [nome, valor] of Object.entries(campos)) await mudar(ctx, nome, valor);
}

async function conferirRollbackDirecao(ctx) {
  const x = controle(ctx, "direction.x");
  x.focus();
  const historicoAntes = ctx.historico.desfazer.length;
  await mudar(ctx, "direction.x", 0);
  const restaurado = controle(ctx, "direction.x");
  assert.equal(ctx.document.activeElement, restaurado);
  assert.equal(+restaurado.value, 1);
  assert.equal(Object.hasOwn(camadaSalva(ctx), "direction"), false);
  assert.equal(ctx.historico.desfazer.length, historicoAntes);
}

async function conferirTexturaMaterial(ctx) {
  const menu = controle(ctx, "material.texture");
  assert.deepEqual(menu.options.map((o) => o.value), ["", TEXTURA, "teste.png"]);
  assert.equal(menu.options[0].textContent, "sem textura");
  assert.deepEqual(Array.from(ctx.folhas), ["teste"]);
  await mudar(ctx, "material.texture", TEXTURA);
  assert.deepEqual(camadaSalva(ctx).material, { texture: TEXTURA });
  await mudar(ctx, "material.texture", "");
  assert.equal(Object.hasOwn(camadaSalva(ctx), "material"), false);
  await ctx.document.getElementById("desfazer").onclick();
  assert.equal(controle(ctx, "material.texture").value, TEXTURA);
  await ctx.document.getElementById("refazer").onclick();
  assert.equal(controle(ctx, "material.texture").value, "");
}

test("particles3d edita emissão, movimento, material e aparência", async () => {
  const ctx = await editor("particles3d");
  await conferirTexturaMaterial(ctx);
  await conferirRollbackDirecao(ctx);
  await editarCampos(ctx, {
    one_shot: true, "direction.y": 2, "direction.x": 0, "direction.z": -1,
    "gravity.x": 1, "gravity.y": -3, "gravity.z": 4,
    "emission.shape": "box", "emission.radius": 2.5, "emission.extents.x": 2, "emission.extents.y": 3, "emission.extents.z": 4,
    "color.r": 2.5, "color.g": 1.2, "color.b": 0.5, "color.a": 0.8,
    "material.texture": TEXTURA, "material.blend": "add", "material.billboard": "fixed_y",
    "material.cull": "disabled", "material.priority": -128,
  });
  await adicionar(ctx, "alpha_curve");
  await inserir(ctx, "alpha_curve", 120, 67.5);
  await adicionar(ctx, "color_ramp");
  await inserir(ctx, "color_ramp", 120, 5);
  const salvo = validar(ctx);
  assert.deepEqual(salvo, {
    type: "particles3d", start: 0, life: 30, amount: 8, one_shot: true,
    direction: [0, 2, -1], gravity: [1, -3, 4], color: [2.5, 1.2, 0.5, 0.8],
    emission: { shape: "box", radius: 2.5, extents: [2, 3, 4] },
    material: { texture: TEXTURA, blend: "add", billboard: "fixed_y", cull: "disabled", priority: -128 },
    alpha_curve: [[0, 1], [0.5, 0.5], [1, 1]], color_ramp: [[0, "#ffffff"], [0.5, "#ffffff"], [1, "#ffffff"]],
  });
  await mudar(ctx, "material.texture", "");
  delete salvo.material.texture;
  assert.deepEqual(validar(ctx), salvo);
});

async function editarRampaHdr(ctx) {
  await inserir(ctx, "color_ramp", 120, 5);
  const editorRampa = grafico(ctx, "color_ramp").parent;
  const [cor, slider, alfa, intensidade] = editorRampa.querySelectorAll("input");
  assert.equal(+slider.max, 1);
  assert.equal(+alfa.max, 1);
  assert.deepEqual(camadaSalva(ctx).color_ramp[1], [0.5, [2, 1, 0.75, 0.75]]);
  alfa.value = "0.375";
  alfa.onchange();
  await ctx.filaDeEdicoes;
  assert.equal(+slider.value, 0.375);
  assert.deepEqual(camadaSalva(ctx).color_ramp[1], [0.5, [2, 1, 0.75, 0.375]]);
  cor.value = "#408020";
  cor.oninput();
  await ctx.filaDeEdicoes;
  assert.deepEqual(camadaSalva(ctx).color_ramp[1], [0.5, [1, 2, 0.5, 0.375]]);
  intensidade.value = "3";
  intensidade.onchange();
  await ctx.filaDeEdicoes;
}

test("trail3d edita textura, largura e rampa HDR homogênea", async () => {
  const pontas = [[0, [2.5, 1.2, 0.5, 1]], [1, [1.5, 0.8, 1, 0.5]]];
  const ctx = await editor("trail3d", { color_ramp: pontas });
  assert.ok(controle(ctx, "texture").options.some((o) => o.value === TEXTURA));
  await editarCampos(ctx, {
    texture: TEXTURA, "scroll.x": 0.25, "scroll.y": -0.5,
    use_red_as_alpha: true, billboard: true, priority: 127,
  });
  await adicionar(ctx, "curve");
  await inserir(ctx, "curve", 120, 22.5);
  await editarRampaHdr(ctx);
  const salvo = validar(ctx);
  assert.deepEqual(salvo, {
    type: "trail3d", start: 0, life: 60, length: 100, texture: TEXTURA, scroll: [0.25, -0.5],
    use_red_as_alpha: true, billboard: true, priority: 127, curve: [[0, 1], [0.5, 1.5], [1, 1]],
    color_ramp: [pontas[0], [0.5, [1.5, 3, 0.75, 0.375]], pontas[1]],
  });
  await mudar(ctx, "texture", "");
  delete salvo.texture;
  assert.deepEqual(validar(ctx), salvo);
});

test("particles 2D alterna blend pela UI", async () => {
  const ctx = await editor("particles");
  assert.equal(controle(ctx, "blend").value, "alpha");
  await mudar(ctx, "blend", "add");
  assert.equal(validar(ctx).blend, "add");
  await mudar(ctx, "blend", "alpha");
  assert.equal(validar(ctx).blend, "alpha");
});

test("particles3d aplica atalho cardinal de direção em um clique", async () => {
  const ctx = await editor("particles3d");
  const btnMaisY = secao(ctx).querySelectorAll("button").find((b) => b.textContent === "+Y");
  btnMaisY.onclick();
  await ctx.filaDeEdicoes;
  assert.deepEqual(validar(ctx).direction, [0, 1, 0]);
});

test("numero3d preserva nós DOM ao editar entre campos numéricos", async () => {
  const ctx = await editor("particles3d");
  const xAntes = controle(ctx, "gravity.x"), yAntes = controle(ctx, "gravity.y");
  await mudar(ctx, "gravity.x", 3);
  assert.equal(controle(ctx, "gravity.x"), xAntes);
  assert.equal(controle(ctx, "gravity.y"), yAntes);
  await mudar(ctx, "gravity.y", -2);
  assert.equal(controle(ctx, "gravity.y"), yAntes);
  assert.equal(validar(ctx).gravity[0], 3);
  assert.equal(validar(ctx).gravity[1], -2);
});
