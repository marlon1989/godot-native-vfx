"use strict";

const test = require("node:test");
const assert = require("node:assert/strict");
const Camera = require("../web/camera_orbita.js");
const { acaoDoTeclado } = require("../web/efeito.js");
const { carregarScripts, esperar, harness, resposta } = require("./vm_harness.js");

const CAMERA = { position: [8, 4, -3], target: [1, -2, 3], fov: 70 };
const POS = "vfx_view_camera_pos";
const ALVO = "vfx_view_camera_target";
const RESET = "vfx_view_camera_reset";

function perto(atual, esperado) {
  assert.equal(atual.length, esperado.length);
  esperado.forEach((valor, i) => assert.ok(Math.abs(atual[i] - valor) < 1e-10, `${atual} ≠ ${esperado}`));
}

test("cria a órbita com defaults por campo e preserva distâncias fora da faixa de zoom", () => {
  const padrao = Camera.criarOrbita();
  assert.equal(padrao.fov, 50);
  assert.deepEqual(padrao.target, [0, -0.5, 0]);
  perto(Camera.posicaoDaOrbita(padrao), [0, 2, 6]);
  assert.deepEqual(Camera.criarOrbita({ fov: 75 }), { ...padrao, fov: 75 });
  perto(Camera.posicaoDaOrbita(Camera.criarOrbita({ target: [1, 0, 0] })), [0, 2, 6]);
  const zero = Camera.criarOrbita({ position: [1, 2, 3], target: [1, 2, 3] });
  perto(Camera.posicaoDaOrbita(zero), [1, 4.5, 9]);
  for (const position of [CAMERA.position, [321, 98, -410], [1, -2, 3.05]]) {
    perto(Camera.posicaoDaOrbita(Camera.criarOrbita({ ...CAMERA, position })), position);
  }
});

test("orbita 360°, limita o pitch e mantém a entrada", () => {
  const s = Camera.criarOrbita(CAMERA), limite = 89 * Math.PI / 180;
  perto(Camera.posicaoDaOrbita(Camera.orbitar(s, 2 * Math.PI / 0.008, 0)), CAMERA.position);
  assert.equal(Camera.orbitar(s, 12, 0).yaw, s.yaw - 12 * 0.008);
  assert.equal(Camera.orbitar(s, 0, 1e4).pitch, limite);
  assert.equal(Camera.orbitar(s, 0, -1e4).pitch, -limite);
  assert.deepEqual(s, Camera.criarOrbita(CAMERA));
});

test("pan move posição e alvo no plano da câmera conforme distância, FOV e altura", () => {
  const s = Camera.criarOrbita({ position: [0, 0, 10], target: [0, 0, 0], fov: 90 });
  perto(Camera.panOrbita(s, 20, 10, 200).target, [-2, 1, 0]);
  perto(Camera.panOrbita({ ...s, dist: 20 }, 20, 10, 200).target, [-4, 2, 0]);
  perto(Camera.panOrbita({ ...s, fov: 60 }, 20, 10, 200).target, [-2 / Math.sqrt(3), 1 / Math.sqrt(3), 0]);
  const rodada = { ...s, yaw: Math.PI / 2, pitch: Math.PI / 6 };
  const movida = Camera.panOrbita(rodada, 20, 10, 200);
  perto(movida.target, [-0.5, Math.sqrt(3) / 2, 2]);
  perto(Camera.posicaoDaOrbita(movida).map((x, i) => x - Camera.posicaoDaOrbita(rodada)[i]), movida.target);
  assert.deepEqual(Camera.panOrbita(s, 20, 10, 0), Camera.panOrbita(s, 20, 10, 360));
  assert.deepEqual(s.target, [0, 0, 0]);
});

test("zoom normaliza roda em pixels, linhas e páginas sem saltar para os limites", () => {
  const s = Camera.criarOrbita(CAMERA);
  assert.equal(Camera.zoomOrbita(s, 32, 0).dist, s.dist * Math.exp(32 * 0.0015));
  assert.deepEqual(Camera.zoomOrbita(s, 2, 1), Camera.zoomOrbita(s, 32, 0));
  assert.deepEqual(Camera.zoomOrbita(s, -1, 2), Camera.zoomOrbita(s, -300, 0));
  assert.equal(Camera.zoomOrbita({ ...s, dist: 210 }, 10, 0).dist, 210);
  assert.ok(Camera.zoomOrbita({ ...s, dist: 210 }, -10, 0).dist < 210);
  assert.equal(Camera.zoomOrbita({ ...s, dist: 0.1 }, -10, 0).dist, 0.1);
  assert.ok(Camera.zoomOrbita({ ...s, dist: 0.1 }, 10, 0).dist > 0.1);
  assert.equal(Camera.zoomOrbita({ ...s, dist: 199 }, 300, 0).dist, 200);
  assert.equal(Camera.zoomOrbita({ ...s, dist: 0.21 }, -300, 0).dist, 0.2);
});

test("foca na origem mantendo posição e FOV", () => {
  for (const position of [CAMERA.position, [0, 4, 0]]) {
    const s = Camera.criarOrbita({ ...CAMERA, position }), focada = Camera.focarOrigem(s);
    perto(Camera.posicaoDaOrbita(focada), position);
    assert.deepEqual(focada.target, [0, 0, 0]);
    assert.equal(focada.fov, s.fov);
    assert.deepEqual(s.target, CAMERA.target);
  }
});

test("foca em um alvo deslocado mantendo posição e FOV", () => {
  const s = Camera.criarOrbita(CAMERA), alvo = [3, -1, 5, 9];
  const focada = Camera.focarOrigem(s, alvo);
  assert.deepEqual(focada.target, [3, -1, 5]);
  perto(Camera.posicaoDaOrbita(focada), CAMERA.position);
  assert.equal(focada.fov, s.fov);
  assert.deepEqual(Camera.focarOrigem(s, null), Camera.focarOrigem(s));
  for (const invalido of [[NaN, 0, 0], [0, 0], "origem"]) {
    const copia = Camera.focarOrigem(s, invalido);
    assert.notEqual(copia, s);
    assert.deepEqual(copia, s);
  }
});

test("usa um afastamento padrão quando o alvo coincide com a câmera", () => {
  const s = Camera.criarOrbita({ position: [0, 0, 6], target: [0, 0, 0] });
  const focada = Camera.focarOrigem(s, [0, 0, 6 + 1e-7]);
  assert.deepEqual(focada.target, [0, 0, 6 + 1e-7]);
  assert.equal(focada.dist, 6.5);
  perto(Camera.posicaoDaOrbita(focada), [0, 2.5, 12 + 1e-7]);
});

function translacao(x, y, z) {
  return [1, 0, 0, 0, 1, 0, 0, 0, 1, x, y, z];
}

test("calcula o centro das camadas 3D ativas, incluindo movimento e trilha fixa", () => {
  const ef = { motion: { velocity: [8, 4, -4] }, layers: [
    { type: "particles3d", start: 30, end: 60, transform: translacao(1, 2, 3) },
    { type: "trail3d", end: null, follow: false, transform: translacao(5, 7, 9) },
    { type: "particles", transform: translacao(100, 100, 100) },
  ] };
  assert.deepEqual(Camera.centroDoEfeito3d(ef, 29), [5, 7, 9]);
  assert.deepEqual(Camera.centroDoEfeito3d(ef, 30), [5, 5.5, 5]);
  assert.deepEqual(Camera.centroDoEfeito3d(ef, 45), [6, 6, 4.5]);
  assert.deepEqual(Camera.centroDoEfeito3d(ef, 60), [5, 7, 9]);
});

test("respeita o último frame de one_shot e usa a média estática sem camadas ativas", () => {
  const ef = { motion: { velocity: [60, 0, 0] }, layers: [
    { type: "particles3d", start: 5, one_shot: true, life: 10, explosiveness: 1, transform: translacao(4, 0, 0) },
    { type: "particles3d", one_shot: true, life: 10, explosiveness: 0.5, transform: translacao(8, 0, 0) },
    { type: "trail3d", start: 25, end: 30, transform: translacao(12, 0, 0) },
  ] };
  assert.deepEqual(Camera.centroDoEfeito3d(ef, 15), [21, 0, 0]);
  assert.deepEqual(Camera.centroDoEfeito3d(ef, 16), [8, 0, 0]);
  assert.deepEqual(Camera.centroDoEfeito3d(ef, 25), [37, 0, 0]);
  assert.deepEqual(Camera.centroDoEfeito3d(ef, 30), [8, 0, 0]);
});

test("normaliza frames, velocidades e translações inválidas", () => {
  for (const ef of [null, { layers: null }, { layers: [null, { type: "particles" }] }]) {
    assert.deepEqual(Camera.centroDoEfeito3d(ef, NaN), [0, 0, 0]);
  }
  const ef = { motion: { velocity: [10, NaN, 10] }, layers: [
    { type: "trail3d", start: NaN, transform: translacao(2, 4, 6) },
    { type: "particles3d", one_shot: true, life: NaN, transform: translacao(9, NaN, 9) },
  ] };
  assert.deepEqual(Camera.centroDoEfeito3d(ef, NaN), [1, 2, 3]);
  assert.deepEqual(Camera.centroDoEfeito3d(ef, -1), [1, 2, 3]);
  assert.deepEqual(Camera.centroDoEfeito3d(ef, 60), [1, 2, 3]);
});

test("reconhece ambos os tipos 3D e ignora deltas não finitos", () => {
  for (const ef of [null, {}, { layers: {} }, { layers: [null, { type: "particles" }] }]) {
    assert.equal(Camera.temCamada3d(ef), false);
  }
  for (const type of ["particles3d", "trail3d"]) assert.equal(Camera.temCamada3d({ layers: [{ type }] }), true);
  const s = Camera.criarOrbita(CAMERA);
  for (const x of [NaN, Infinity, -Infinity]) {
    assert.deepEqual(Camera.orbitar(s, x, 1), s);
    assert.deepEqual(Camera.orbitar(s, 1, x), s);
    assert.deepEqual(Camera.panOrbita(s, x, 1, 360), s);
    assert.deepEqual(Camera.panOrbita(s, 1, x, 360), s);
    assert.deepEqual(Camera.panOrbita(s, 1, 1, x), s);
    assert.deepEqual(Camera.zoomOrbita(s, x, 0), s);
    assert.deepEqual(Camera.zoomOrbita(s, 1, x), s);
  }
});

test("C, R e F funcionam fora de controles sem Ctrl, Meta ou Alt", () => {
  for (const [letra, acao] of [["c", "alternarCamera"], ["r", "resetarCamera"], ["f", "focarOrigem"]]) {
    for (const key of [letra, letra.toUpperCase()]) {
      assert.equal(acaoDoTeclado({ key }, { tag: "CANVAS" }), acao);
      for (const mod of ["ctrlKey", "metaKey", "altKey"]) {
        assert.equal(acaoDoTeclado({ key, [mod]: true }, { tag: "CANVAS" }), null);
      }
      for (const tag of ["INPUT", "SELECT", "TEXTAREA", "BUTTON"]) {
        assert.equal(acaoDoTeclado({ key }, { tag }), null);
      }
    }
  }
});

function efeito(id, camera = CAMERA, type = "particles3d") {
  return { id, camera, duration: 60, seed: 1, layers: [{ type }] };
}

function comEventos(no) {
  no.eventos = {};
  no.addEventListener = (tipo, acao, opcoes) => { no.eventos[tipo] = { acao, opcoes }; };
  no.disparar = (tipo, campos) => {
    const ev = { target: no, ...campos, preventDefault() { this.prevenido = true; } };
    no["on" + tipo]?.(ev);
    no.eventos[tipo]?.acao(ev);
    return ev;
  };
  return no;
}

function montarCanvas(no) {
  const classes = new Set();
  return Object.assign(comEventos(no), {
    tagName: "CANVAS", clientHeight: 240, focos: 0, captura: null, classes,
    classList: { add: (c) => classes.add(c), remove: (c) => classes.delete(c) },
    focus() { this.focos++; },
    setPointerCapture(id) { this.captura = id; },
    hasPointerCapture(id) { return this.captura === id; },
    releasePointerCapture(id) { assert.equal(this.captura, id); this.captura = null; },
  });
}

function editor(t, inicial = efeito("a")) {
  const h = harness(t, JSON.stringify(inicial), { listagem: "[]" });
  const { ctx } = h, doc = comEventos(ctx.document);
  carregarScripts(ctx, ["camera_orbita.js"]);
  h.camera = [];
  h.canvas = montarCanvas(doc.getElementById("canvas"));
  h.modo = Object.assign(comEventos(doc.getElementById("cameraModo")), { value: "fixa", blur() { this.desfocado = true; } });
  h.reset = Object.assign(comEventos(doc.getElementById("resetarCamera")), { blur() { this.desfocado = true; } });
  comEventos(ctx.window);
  Object.assign(ctx, { carregarShaders: async () => {}, confirm: () => true, prompt: () => "novo" });
  ctx.Module.FS = { readFile: () => "" };
  const ccall = ctx.Module.ccall;
  ctx.Module.ccall = (nome, tipo, tipos, args) => {
    if (nome.startsWith("vfx_view_camera_")) h.camera.push({ nome, tipo, tipos: [...tipos], args: [...args] });
    return ccall(nome, tipo, tipos, args);
  };
  ctx.ligarControles();
  return h;
}

function tecla(h, key) {
  return h.ctx.document.disparar("keydown", { target: h.canvas, key });
}

function vista(h, s) {
  const [pos, alvo] = h.camera.slice(-2);
  assert.equal(pos?.nome, POS);
  assert.equal(alvo?.nome, ALVO);
  for (const call of [pos, alvo]) {
    assert.equal(call.tipo, null);
    assert.deepEqual(call.tipos, ["number", "number", "number"]);
  }
  perto(pos.args, Camera.posicaoDaOrbita(s));
  perto(alvo.args, s.target);
}

function ponteiro(h, tipo, campos) {
  return h.canvas.disparar(tipo, { pointerId: 1, clientX: 10, clientY: 20, button: 0, ...campos });
}

test("seletor, teclas e botão controlam a câmera apenas em 3D", async (t) => {
  const h = editor(t, efeito("a", CAMERA, "particles"));
  assert.equal(await h.ctx.aplicar(false), true);
  assert.equal(h.modo.disabled, true);
  assert.equal(h.modo.title, "Disponível em efeitos com camadas 3D");
  for (const key of ["c", "r", "f"]) tecla(h, key);
  assert.equal(ponteiro(h, "pointerdown").prevenido, undefined);
  assert.deepEqual(h.camera, []);
  await h.ctx.editar(() => { h.ctx.efeito.layers[0].type = "trail3d"; });
  assert.equal(h.modo.disabled, false);
  assert.equal(h.modo.title, "");
  h.modo.value = "orbita";
  h.modo.disparar("change");
  assert.equal(h.modo.desfocado, true);
  assert.equal(h.reset.hidden, false);
  assert.ok(h.canvas.classes.has("orbita"));
  vista(h, Camera.criarOrbita(CAMERA));
  tecla(h, "F");
  vista(h, Camera.focarOrigem(Camera.criarOrbita(CAMERA)));
  h.reset.disparar("click");
  vista(h, Camera.criarOrbita(CAMERA));
  tecla(h, "C");
  assert.equal(h.modo.value, "fixa");
  assert.equal(h.reset.hidden, true);
  assert.equal(h.canvas.classes.has("orbita"), false);
  assert.deepEqual(h.camera.at(-1), { nome: RESET, tipo: null, tipos: [], args: [] });
});

test("reset pelo botão desfoca e mantém os atalhos C, R e F ativos", (t) => {
  const h = editor(t), inicial = Camera.criarOrbita(CAMERA);
  tecla(h, "C");
  tecla(h, "F");
  h.reset.disparar("click");
  assert.equal(h.reset.desfocado, true);
  vista(h, inicial);
  assert.equal(tecla(h, "F").prevenido, true);
  vista(h, Camera.focarOrigem(inicial));
  assert.equal(tecla(h, "R").prevenido, true);
  vista(h, inicial);
  assert.equal(tecla(h, "C").prevenido, true);
  assert.equal(h.camera.at(-1).nome, RESET);
});

test("F mira no projétil no frame do runtime e consulta o efeito em abertura", (t) => {
  const inicial = efeito("projetil");
  inicial.layers[0].transform = translacao(1, 2, 3);
  inicial.motion = { velocity: [8, 4, -4] };
  const h = editor(t, inicial), ccall = h.ctx.Module.ccall;
  let frame = 45;
  h.ctx.Module.ccall = (nome, ...args) => nome === "vfx_frame" ? frame : ccall(nome, ...args);
  tecla(h, "C");
  tecla(h, "F");
  assert.deepEqual(h.camera.at(-1), { nome: ALVO, tipo: null, tipos: ["number", "number", "number"], args: [7, 5, 0] });
  h.ctx.emAbertura = { efeito: { layers: [{ type: "trail3d", transform: translacao(-2, 4, 6) }] } };
  tecla(h, "F");
  assert.deepEqual(h.camera.at(-1).args, [-2, 4, 6]);
  h.ctx.emAbertura = null;
  frame = NaN;
  tecla(h, "F");
  assert.deepEqual(h.camera.at(-1).args, [1, 2, 3]);
});

test("recalcula a altura visível do topo ao mudar câmera ou marca de salvo", (t) => {
  const h = editor(t), painel = h.ctx.document.getElementById("painel"), topo = { offsetHeight: 90 };
  painel.querySelector = (seletor) => seletor === ".topo-fixo" ? topo : null;
  tecla(h, "C");
  assert.equal(painel.style.scrollPaddingTop, "90px");
  topo.offsetHeight = 116;
  h.ctx.atualizarMarcador();
  assert.equal(painel.style.scrollPaddingTop, "116px");
});

test("arrastar, zoom, reset e foco preservam o efeito, a marca de salvo e o histórico", (t) => {
  const h = editor(t), inicial = Camera.criarOrbita(CAMERA), salvo = h.ctx.salvo;
  const historico = JSON.stringify(h.ctx.historico);
  tecla(h, "c");
  let s = inicial;
  for (const campos of [{ button: 0 }, { button: 1 }, { button: 2 }, { button: 0, shiftKey: true }]) {
    assert.equal(ponteiro(h, "pointerdown", campos).prevenido, true);
    assert.equal(h.canvas.captura, 1);
    assert.ok(h.canvas.classes.has("arrastando"));
    ponteiro(h, "pointermove", { clientX: 40, clientY: 32 });
    s = campos.button || campos.shiftKey ? Camera.panOrbita(s, 30, 12, 240) : Camera.orbitar(s, 30, 12);
    vista(h, s);
    ponteiro(h, "pointerup");
    assert.equal(h.canvas.captura, null);
  }
  assert.equal(h.canvas.focos, 4);
  assert.equal(h.canvas.eventos.wheel.opcoes.passive, false);
  assert.equal(h.canvas.disparar("wheel", { deltaY: -2, deltaMode: 1 }).prevenido, true);
  s = Camera.zoomOrbita(s, -2, 1);
  vista(h, s);
  tecla(h, "f");
  vista(h, Camera.focarOrigem(s));
  tecla(h, "R");
  vista(h, inicial);
  assert.equal(h.ctx.serializar(h.ctx.efeito), salvo);
  assert.equal(h.ctx.naoSalvo(), false);
  assert.equal(JSON.stringify(h.ctx.historico), historico);
});

test("cancelamento, blur e saída encerram a captura e o modo fixo fica silencioso", async (t) => {
  const h = editor(t);
  tecla(h, "c");
  for (const encerrar of [() => ponteiro(h, "pointercancel"), () => h.ctx.window.disparar("blur"), () => tecla(h, "c")]) {
    ponteiro(h, "pointerdown");
    const antes = h.camera.length;
    ponteiro(h, "pointermove", { pointerId: 2, clientX: 40 });
    assert.equal(h.camera.length, antes);
    encerrar();
    assert.equal(h.canvas.captura, null);
    assert.equal(h.canvas.classes.has("arrastando"), false);
    const depois = h.camera.length;
    ponteiro(h, "pointermove", { clientX: 40 });
    assert.equal(h.camera.length, depois);
  }
  const total = h.camera.length;
  tecla(h, "r");
  tecla(h, "f");
  assert.equal(h.canvas.disparar("wheel", { deltaY: 5, deltaMode: 0 }).prevenido, undefined);
  await h.ctx.aplicar(true);
  assert.equal(h.camera.length, total);
  assert.equal(h.camera.filter((x) => x.nome === RESET).length, 1);
});

function orbitar(h) {
  tecla(h, "c");
  ponteiro(h, "pointerdown");
  ponteiro(h, "pointermove", { clientX: 40, clientY: 32 });
  ponteiro(h, "pointerup");
  return Camera.orbitar(Camera.criarOrbita(CAMERA), 30, 12);
}

async function abrir(h, ef) {
  const abertura = h.ctx.abrir(`${ef.id}.json`);
  h.fila.shift().ok(resposta(JSON.stringify(ef)));
  await abertura;
}

test("edição, desfazer e refazer reaplicam a vista e remover a última camada 3D sai da órbita", async (t) => {
  const h = editor(t), s = orbitar(h);
  await h.ctx.editar(() => { h.ctx.efeito.duration = 90; });
  vista(h, s);
  await h.ctx.andarHistorico("desfazer");
  assert.equal(h.ctx.efeito.duration, 60);
  vista(h, s);
  await h.ctx.andarHistorico("refazer");
  assert.equal(h.ctx.efeito.duration, 90);
  vista(h, s);
  ponteiro(h, "pointerdown");
  await h.ctx.editar(() => { h.ctx.efeito.layers = []; });
  assert.equal(h.modo.value, "fixa");
  assert.equal(h.modo.disabled, true);
  assert.equal(h.canvas.captura, null);
  assert.equal(h.camera.at(-1).nome, RESET);
});

test("abrir e importar iniciam órbita da nova câmera e Novo volta ao modo fixo", async (t) => {
  const h = editor(t);
  const aberta = efeito("aberta", { position: [-6, 3, 8], target: [2, 1, 0] });
  const importada = efeito("importada", { fov: 85 }, "trail3d");
  orbitar(h);
  await abrir(h, aberta);
  vista(h, Camera.criarOrbita(aberta.camera));
  h.ctx.GodotImport = { importarTscn: () => importada };
  await h.ctx.importarGodot("/importada.tscn");
  vista(h, Camera.criarOrbita(importada.camera));
  await h.ctx.novo();
  assert.equal(h.ctx.efeito.id, "novo");
  assert.equal(h.modo.value, "fixa");
  assert.equal(h.modo.disabled, true);
  assert.equal(h.camera.at(-1).nome, RESET);
  assert.equal(h.camera.filter((x) => x.nome === RESET).length, 1);
});

test("abertura recusada ou 2D superada preserva a órbita do efeito confirmado", async (t) => {
  const h = editor(t), s = orbitar(h), aplicar = h.ctx.aplicarTroca;
  h.erroDaCarga = (json) => JSON.parse(json).id === "recusada" ? "recusada" : "";
  const antes = h.camera.length;
  await abrir(h, efeito("recusada", CAMERA, "particles"));
  assert.equal(h.camera.length, antes);
  let liberar;
  h.ctx.aplicarTroca = () => aplicar().then((ok) => new Promise((r) => { liberar = () => r(ok); }));
  const antiga = abrir(h, efeito("superada", CAMERA, "particles"));
  await esperar();
  h.ctx.aplicarTroca = aplicar;
  await abrir(h, efeito("recusada"));
  liberar();
  await antiga;
  assert.equal(h.ctx.efeito.id, "a");
  assert.equal(h.modo.value, "orbita");
  assert.equal(h.modo.disabled, false);
  assert.equal(h.camera.some((x) => x.nome === RESET), false);
  vista(h, s);
});
