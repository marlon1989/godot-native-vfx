const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const { spawnSync } = require("node:child_process");
const { presetImpacto, presetProjetil, opcoesImpacto } = require("../web/marco_impacto.js");
const { quadrosComparacao } = require("../web/marco_comparacao.js");
const { prepararGodot, empacotarGodot } = require("../web/godot_export_zip.js");
const { carregarScripts, esperar, resposta, harness } = require("./vm_harness.js");

const SHELL = fs.readFileSync(path.join(__dirname, "../web/shell.html"), "utf8");
const CAMERA = { position: [2.4, 2.6, 8], target: [2.4, 0, 0], fov: 50 };
const PARTICULA = "demo/Textures/Texture04.png";
const FEIXE = "demo/Textures/Beam01.png";
const lerAsset = (nome) => fs.readFileSync(path.join(__dirname, "../sprites", nome));
const projetilTeste = (id) => ({ ...presetImpacto(id), duration: 96, camera: structuredClone(CAMERA) });

function validarComParser(efeito) {
  const binario = process.env.VFX_PARSE_CHECK;
  assert.ok(binario, "VFX_PARSE_CHECK é obrigatório");
  const pasta = fs.mkdtempSync(path.join(os.tmpdir(), "projetil-"));
  const arquivo = path.join(pasta, "base.json");
  try {
    fs.writeFileSync(arquivo, JSON.stringify(efeito));
    const r = spawnSync(binario, [arquivo], { encoding: "utf8" });
    assert.equal(r.status, 0, r.stderr || r.stdout || String(r.error));
  } finally {
    fs.unlinkSync(arquivo);
    fs.rmdirSync(pasta);
  }
}

test("presetProjetil base passa no parser e define as quatro camadas", () => {
  const ef = presetProjetil("base");
  validarComParser(ef);
  const { layers, ...raiz } = ef;
  assert.deepEqual(raiz, {
    id: "base", duration: 96, seed: 17, color_space: "linear", camera: CAMERA, motion: { velocity: [6, 0, 0] },
  });
  assert.deepEqual(layers.map((c) => [c.type, c.start, c.end, c.follow !== false]), [
    ["particles3d", 0, 12, false], ["particles3d", 0, 48, true],
    ["trail3d", 0, 48, true], ["particles3d", 48, 96, false],
  ]);
  const [clarao, nucleo, rastro, impacto] = layers;
  assert.deepEqual(clarao.transform?.slice(9) ?? [0, 0, 0], [0, 0, 0]);
  assert.deepEqual(impacto.transform.slice(9), [4.8, 0, 0]);
  assert.equal(clarao.one_shot, true);
  assert.equal(impacto.one_shot, true);
  assert.equal(nucleo.local_coords, true);
  assert.deepEqual([clarao, nucleo, impacto].map((c) => c.material.texture), [PARTICULA, PARTICULA, PARTICULA]);
  assert.equal(rastro.texture, FEIXE);
  assert.equal(rastro.length, 18);
  assert.ok(rastro.color_ramp[0][1][3] > 0);
  assert.deepEqual([rastro.color_ramp.at(-1)[0], rastro.color_ramp.at(-1)[1][3]], [1, 0]);
});

function conferirCamadasExportadas(cena, camadas) {
  const nomes = Array.from(cena.matchAll(/^\[node name="([^"]+)" type="GPUParticles3D" parent="([^"]+)"\]\r?$/gm));
  assert.equal(nomes.length, 4);
  assert.deepEqual(nomes.map((n) => n[2]), [".", "Mover", "Mover", "."]);
  const [clarao, nucleo, rastro, impacto] = nomes.map((n) => n[1]);
  assert.deepEqual(nomes.map((n) => n[1]), camadas.map((c) => c.name));
  assert.ok(cena.includes('delays = { "' + impacto + '": 0.8 }'));
  assert.ok(cena.includes('ends = { "' + clarao + '": 0.2, "' + nucleo + '": 0.8, "' +
    rastro + '": 0.8, "' + impacto + '": 1.6 }'));
  assert.match(cena.slice(nomes[3].index), /transform = Transform3D\(1, 0, 0, 0, 1, 0, 0, 0, 1, 4\.8, 0, 0\)/);
}

test("ZIP jogável do projétil preserva identidade, assets, hierarquia e tempos", () => {
  const ef = presetProjetil("base"), opcoes = opcoesImpacto("vfx/proj/base");
  const pacote = prepararGodot(ef, lerAsset, opcoes);
  const cena = Buffer.from(pacote.entradas[0].dados).toString();
  assert.match(cena, /\[node name="base" type="Node3D"\]/);
  assert.match(cena, /\[node name="Mover" type="Node3D" parent="\."\]/);
  assert.match(cena, /velocity = Vector3\(6, 0, 0\)/);
  assert.deepEqual(pacote.entradas.map((e) => e.nome).sort(),
    ["Textures/Beam01.png", "Textures/Texture04.png", "base.tscn"]);
  for (const arquivo of ["Beam01.png", "Texture04.png"]) {
    assert.ok(cena.includes('path="res://vfx/proj/base/Textures/' + arquivo + '"'));
  }
  conferirCamadasExportadas(cena, ef.layers);
  const zip = empacotarGodot(ef, lerAsset, opcoes);
  assert.equal(zip.nome, "base.zip");
  assert.equal(Buffer.from(zip.bytes).readUInt32LE(0), 0x04034b50);
});

test("opcoesImpacto rejeita destino com caminho absoluto, travessia ou separador inválido", () => {
  for (const nome of ["", "/vfx/proj", "res://vfx/proj", "vfx/../base", "vfx\\proj", "vfx//proj", "vfx/proj/"]) {
    assert.throws(() => opcoesImpacto(nome), /pasta relativa/);
  }
});

function figura() {
  const botoes = [{}, {}], legenda = { textContent: "" }, imagem = { removeAttribute(k) { delete this[k]; } };
  return {
    botoes, legenda, imagem,
    querySelector: (s) => s === "img" ? imagem : legenda,
    querySelectorAll: () => botoes,
  };
}

function interceptarCapturas(h) {
  h.capturas = [];
  h.capturasFrames = [];
  const modulo = h.ctx.Module, chamar = modulo.ccall;
  modulo.HEAPU8 = Uint8Array.of(1);
  modulo.ccall = (nome, tipo, tipos, valores) => {
    if (nome === "vfx_capture_strip") h.capturas.push(Array.from(valores));
    else if (nome === "vfx_capture_frames") h.capturasFrames.push(Array.from(valores));
    else return chamar(nome, tipo, tipos, valores);
    return 1;
  };
}

function conferirSemCaptura(h) {
  assert.deepEqual(h.capturas, []);
  assert.deepEqual(h.capturasFrames, []);
}

function comComparador(t, inicial = presetImpacto("a")) {
  const h = harness(t, JSON.stringify(inicial)), { ctx } = h, obter = ctx.document.getElementById;
  h.figuras = Array.from({ length: 3 }, figura);
  h.el = ctx.document.getElementById = (id) => {
    const i = /^comparacao([0-2])$/.exec(id);
    return i ? h.figuras[+i[1]] : obter(id);
  };
  h.el("compararImpacto").querySelectorAll = () => h.figuras;
  for (const [, script] of SHELL.matchAll(/<script src="(marco_\w+\.js)"><\/script>/g)) carregarScripts(ctx, [script]);
  h.pedidos = [];
  h.downloads = [];
  interceptarCapturas(h);
  Object.assign(ctx, {
    fetch: (url, opcoes) => new Promise((ok, rejeitar) => h.pedidos.push({ url, opcoes, ok, rejeitar })),
    Blob, URL: { createObjectURL: () => "blob:" + (h.capturas.length + h.capturasFrames.length), revokeObjectURL() {} },
    GodotExportZip: { prepararGodot() {}, empacotarGodot: (ef) => ({ nome: ef.id + ".zip", bytes: [] }) },
    baixarBytes: (nome) => h.downloads.push(nome), prompt: () => "variante", confirm: () => true,
  });
  ctx.ligarMarcoImpacto();
  return h;
}

function responder(h, url, corpo, ok = true) {
  const pedido = h.pedidos.shift();
  assert.equal(pedido?.url, url);
  pedido.ok(resposta(JSON.stringify(corpo), ok));
}

async function abrirEfeito(h, efeito) {
  const nome = efeito.id + ".json", aberto = h.ctx.abrir(nome);
  responder(h, "/vfx/" + nome, efeito);
  await aberto;
}

async function capturar(h, i) {
  const captura = h.figuras[i].botoes[0].onclick();
  if (h.ctx.efeito.duration === 96) responder(h, "/vfx/" + h.ctx.ARQUIVO, h.ctx.efeito);
  await captura;
}

const tiras = (h) => h.figuras.map(({ imagem, legenda }) => [imagem.src, legenda.textContent]);

test("botão Novo projétil cria o preset e o comparador exibe o arquivo ativo", async (t) => {
  assert.match(SHELL, /id="novoImpacto"[^>]*>[^<]+<\/button>\s*<button id="novoProjetil">Novo projétil 3D<\/button>/);
  assert.match(SHELL, /id="compararImpacto"[^>]*>[\s\S]*?id="arquivoAtivoImpacto"/);
  const h = comComparador(t);
  assert.match(h.el("arquivoAtivoImpacto").textContent, /a\.json/);
  const novo = h.el("novoProjetil").onclick();
  responder(h, "/vfx/", ["a.json"]);
  await esperar();
  responder(h, "/vfx/", ["a.json"]);
  await novo;
  assert.equal(h.ctx.serializar(h.ctx.efeito), h.ctx.serializar(presetProjetil("variante")));
  assert.match(h.el("arquivoAtivoImpacto").textContent, /variante\.json/);
});

test("alternar efeitos preserva as três tiras de cada duração e usa passos de 12 e 8", async (t) => {
  const h = comComparador(t);
  for (let i = 0; i < 3; i++) await capturar(h, i);
  const impactos = tiras(h);
  await abrirEfeito(h, projetilTeste("b"));
  assert.deepEqual(tiras(h), Array.from({ length: 3 }, () => [undefined, "Sem captura"]));
  for (let i = 0; i < 3; i++) await capturar(h, i);
  const projeteis = tiras(h);
  await abrirEfeito(h, presetImpacto("a"));
  assert.deepEqual(tiras(h), impactos);
  await abrirEfeito(h, projetilTeste("b"));
  assert.deepEqual(tiras(h), projeteis);
  assert.deepEqual(h.capturas, [[12, 0], [12, 0], [12, 0], [8, 0], [8, 0], [8, 0]]);
  assert.deepEqual(h.capturasFrames, []);
  assert.deepEqual(Array.from({ length: Math.ceil(h.ctx.efeito.duration / h.capturas[3][0]) },
    (_, i) => i * h.capturas[3][0]), [0, 8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88]);
});

test("comparador inclui o flash no quadro 49 do projétil", async (t) => {
  const ef = { ...presetProjetil("a"), color_space: "srgb" };
  ef.layers.push({ type: "flash", color: "#ffffff", frames: 2, start: 49 });
  validarComParser(ef);
  const quadros = [0, 8, 16, 24, 32, 40, 48, 49, 56, 64, 72, 80, 88];
  assert.deepEqual(quadrosComparacao(ef, 8, 96), quadros);
  const h = comComparador(t, ef);
  await capturar(h, 0);
  assert.deepEqual(h.capturasFrames, [[quadros.join(","), 0]]);
  assert.deepEqual(h.capturas, []);
});

test("quadros descobertos respeitam o fim da tira e o instante visível de cada camada", () => {
  const layers = [
    { type: "flash", start: 58, frames: 5, end: null },
    { type: "trail3d", start: 13, end: 16 },
    { type: "particles", start: 25, end: 28, rate: 30, life: { min: 5, max: 5 } },
    { type: "particles3d", start: 33, one_shot: true, amount: 1, life: 3, end: 0 },
  ];
  assert.deepEqual(quadrosComparacao({ layers }, 12, 60), [0, 12, 14, 24, 26, 34, 36, 48, 58]);
});

for (const type of ["trail", "trail3d"]) {
  test(`rastro ${type} precisa de dois pontos quando começa na grade`, () => {
    const layers = [{ type, start: 12, end: 15 }];
    assert.deepEqual(quadrosComparacao({ layers }, 12, 24), [0, 12, 13]);
  });
}

test("partículas sem burst aparecem ao completar a primeira emissão", () => {
  const camada = { type: "particles", start: 13, end: 18, burst: 0, rate: 15, life: { min: 5, max: 5 } };
  assert.deepEqual(quadrosComparacao({ layers: [camada] }, 12, 24), [0, 12, 16]);
  assert.deepEqual(quadrosComparacao({ layers: [camada] }, 7, 21), [0, 7, 14, 16]);
});

test("comparador inclui a primeira emissão 2D quando as partículas expiram entre quadros da grade", () => {
  const layers = [{ type: "particles", start: 14, end: 25, burst: 0, rate: 15, life: { min: 1, max: 1 } }];
  assert.deepEqual(quadrosComparacao({ layers }, 12, 36), [0, 12, 17, 24]);
  assert.deepEqual(quadrosComparacao({ layers }, 7, 28), [0, 7, 14, 21]);
});

test("comparador descarta a segunda emissão 3D one_shot no limite life - 1", () => {
  const layers = [{ type: "particles3d", start: 34, amount: 2, life: 2, explosiveness: 0, one_shot: true }];
  assert.deepEqual(quadrosComparacao({ layers }, 12, 48), [0, 12, 24, 35, 36]);
});

test("partículas 3D one_shot expiram após a vida da última partícula emitida", () => {
  const camada = { type: "particles3d", start: 29, amount: 2, life: 4, explosiveness: 0, one_shot: true };
  assert.deepEqual(quadrosComparacao({ layers: [camada] }, 12, 48), [0, 12, 24, 30, 36]);
  const fracionaria = { ...camada, start: 30, amount: 3, explosiveness: 0.2 };
  assert.deepEqual(quadrosComparacao({ layers: [fracionaria] }, 12, 48), [0, 12, 24, 36]);
});

for (const [nome, preset] of [["impacto", presetImpacto], ["projétil", projetilTeste]]) {
  test(`comparação de ${nome} exige duração, câmera e seed compatíveis`, async (t) => {
    const h = comComparador(t, preset("a"));
    await capturar(h, 0);
    assert.deepEqual(h.capturas.pop(), [preset === presetImpacto ? 12 : 8, 0]);
    const antes = tiras(h);
    for (const mudanca of [{ seed: 18 }, { camera: { ...CAMERA, fov: 51 } }, { duration: 75 }]) {
      const ef = { ...preset("b"), ...mudanca };
      await abrirEfeito(h, ef);
      await h.figuras[1].botoes[0].onclick();
      conferirSemCaptura(h);
      assert.equal(h.pedidos.length, 0);
      if (mudanca.duration === undefined) assert.deepEqual(tiras(h), antes);
    }
  });
}

async function conferirBloqueio(h) {
  const botoes = [h.el("criarVariante"), h.figuras[0].botoes[0], h.el("exportarImpacto")];
  assert.deepEqual(botoes.map((b) => b.disabled), [true, true, true]);
  const pedidos = h.pedidos.length;
  await Promise.all(botoes.map((b) => b.onclick()));
  assert.equal(h.pedidos.length, pedidos);
  conferirSemCaptura(h);
  assert.deepEqual(h.downloads, []);
}

test("ações bloqueadas antes da resposta de abrir e novo, inclusive na edição", async (t) => {
  const h = comComparador(t), b = h.ctx.abrir("b.json");
  await conferirBloqueio(h);
  responder(h, "/vfx/b.json", presetImpacto("b"));
  await b;
  assert.equal(h.el("criarVariante").disabled, false);
  const novo = h.ctx.novo(presetImpacto);
  await conferirBloqueio(h);
  responder(h, "/vfx/", ["b.json"]);
  await esperar();
  responder(h, "/vfx/", ["b.json"]);
  await novo;
  const aplicar = h.ctx.aplicar;
  let terminar;
  h.ctx.aplicar = (...args) => new Promise((ok) => { terminar = () => ok(aplicar(...args)); });
  const edicao = h.ctx.editar(() => { h.ctx.efeito.seed++; });
  await esperar();
  await conferirBloqueio(h);
  terminar();
  await edicao;
  assert.equal(h.el("criarVariante").disabled, false);
});

for (const rejeitar of [false, true]) {
  test(`salvar espera PUT OK e mantém ações bloqueadas após ${rejeitar ? "rejeição" : "HTTP 404"}`, async (t) => {
    const h = comComparador(t), salvo = h.ctx.salvo;
    h.ctx.efeito.seed++;
    const p = h.ctx.salvar(), put = h.pedidos.shift();
    assert.equal(put.opcoes.method, "PUT");
    assert.equal(h.ctx.salvo, salvo);
    assert.equal(h.ctx.naoSalvo(), true);
    await conferirBloqueio(h);
    if (rejeitar) put.rejeitar(new Error("offline"));
    else put.ok(resposta("", false));
    await p;
    assert.equal(h.ctx.salvo, salvo);
    assert.equal(h.ctx.naoSalvo(), true);
    await conferirBloqueio(h);
    const nova = h.ctx.salvar();
    responder(h, "/vfx/a.json", null);
    await esperar();
    responder(h, "/vfx/", ["a.json"]);
    await nova;
    assert.equal(h.ctx.naoSalvo(), false);
    assert.equal(h.el("criarVariante").disabled, false);
  });
}

test("PUT atrasado não muda o estado salvo de outro arquivo", async (t) => {
  const h = comComparador(t);
  h.ctx.efeito.seed++;
  const p = h.ctx.salvar(), put = h.pedidos.shift();
  await abrirEfeito(h, presetImpacto("b"));
  put.ok(resposta("", false));
  await p;
  assert.equal(h.ctx.ARQUIVO, "b.json");
  assert.equal(h.ctx.naoSalvo(), false);
  assert.equal(h.el("erroTexto").textContent, "");
});

test("captura e exportação do projétil exigem salvo e conferem o disco", async (t) => {
  const h = comComparador(t, projetilTeste("a"));
  const acoes = [h.figuras[0].botoes[0], h.el("exportarImpacto")];
  h.ctx.efeito.seed++;
  h.ctx.atualizarMarcador();
  assert.deepEqual(acoes.map((b) => b.disabled), [true, true]);
  for (const b of acoes) await b.onclick();
  assert.equal(h.pedidos.length, 0);
  h.ctx.efeito.seed--;
  for (const b of acoes) {
    const p = b.onclick();
    responder(h, "/vfx/a.json", { ...h.ctx.efeito, seed: 99 });
    await p;
    assert.match(h.el("erroTexto").textContent, /disco/);
  }
  conferirSemCaptura(h);
  assert.deepEqual(h.downloads, []);
  await capturar(h, 0);
  const exportado = h.el("exportarImpacto").onclick();
  responder(h, "/vfx/a.json", h.ctx.efeito);
  await exportado;
  assert.deepEqual(h.downloads, ["a.zip"]);
});

test("abrir fora de ordem e aviso antigo de disco não reabrem efeito", async (t) => {
  const h = comComparador(t);
  const disco = h.ctx.aoMudarEmDisco("a.json"), aviso = h.pedidos.shift();
  let fimDeB;
  const b = h.ctx.abrir("b.json"), pedidoB = h.pedidos.shift();
  pedidoB.ok({ ok: true, text: () => new Promise((ok) => { fimDeB = ok; }) });
  await esperar();
  await abrirEfeito(h, projetilTeste("c"));
  fimDeB(JSON.stringify(presetImpacto("b")));
  aviso.ok(resposta(JSON.stringify(presetImpacto("externo"))));
  await b;
  await esperar();
  assert.equal(h.pedidos.length, 0, "nenhum GET para reabrir a.json");
  await disco;
  assert.equal(h.ctx.ARQUIVO, "c.json");
  assert.match(h.el("arquivoAtivoImpacto").textContent, /c\.json/);
});

test("comparação ignora conferências fora de ordem e referentes a tira substituída", async (t) => {
  const h = comComparador(t);
  await capturar(h, 0);
  const antiga = h.ctx.conferirComparacaoImpacto("a.json"), pedidoAntigo = h.pedidos.shift();
  const nova = h.ctx.conferirComparacaoImpacto("a.json");
  responder(h, "/vfx/a.json", presetImpacto("a"));
  await nova;
  pedidoAntigo.ok(resposta(JSON.stringify({ ...presetImpacto("a"), seed: 99 })));
  await antiga;
  assert.equal(h.figuras[0].legenda.textContent, "a.json");
  const atrasada = h.ctx.conferirComparacaoImpacto("a.json"), pedido = h.pedidos.shift();
  await capturar(h, 0);
  const atual = tiras(h);
  pedido.ok(resposta(JSON.stringify({ ...presetImpacto("a"), seed: 99 })));
  await atrasada;
  assert.deepEqual(tiras(h), atual);
  await abrirEfeito(h, presetImpacto("b"));
  assert.deepEqual(tiras(h), atual);
});

test("captura atrasada não substitui tira de pedido mais recente na mesma posição", async (t) => {
  const h = comComparador(t, projetilTeste("a"));
  const captura = h.figuras[0].botoes[0].onclick(), antiga = h.pedidos.shift();
  assert.equal(antiga?.url, "/vfx/a.json");
  await capturar(h, 0);
  assert.deepEqual(h.capturas.pop(), [8, 0]);
  const atual = tiras(h);
  antiga.ok(resposta(JSON.stringify(h.ctx.efeito)));
  await captura;
  conferirSemCaptura(h);
  assert.deepEqual(tiras(h), atual);
});

for (const primeira of ["captura", "exportação"]) {
  for (const offline of [false, true]) {
    test(`respostas atrasadas preservam o efeito ativo (${primeira} primeiro, offline ${offline})`, async (t) => {
      const h = comComparador(t, projetilTeste("a"));
      const captura = h.figuras[0].botoes[0].onclick(), pedido = h.pedidos.shift();
      const exportado = h.el("exportarImpacto").onclick(), exportacao = h.pedidos.shift();
      assert.equal(pedido?.url, "/vfx/a.json");
      assert.equal(exportacao?.url, "/vfx/a.json");
      let corpo;
      pedido.ok({ ok: true, text: () => new Promise((ok) => { corpo = ok; }) });
      await esperar();
      await abrirEfeito(h, projetilTeste("b"));
      await capturar(h, 0);
      assert.deepEqual(h.capturas.pop(), [8, 0]);
      const atual = tiras(h), texto = JSON.stringify(projetilTeste("a"));
      const resolver = [() => corpo(texto), () => offline ? exportacao.rejeitar(new Error("offline")) :
        exportacao.ok(resposta(texto))];
      if (primeira === "exportação") resolver.reverse();
      for (const entregar of resolver) {
        entregar();
        await esperar();
      }
      await Promise.all([captura, exportado]);
      conferirSemCaptura(h);
      assert.equal(h.ctx.ARQUIVO, "b.json");
      assert.deepEqual(h.downloads, []);
      assert.deepEqual(tiras(h), atual);
      assert.equal(h.el("erroTexto").textContent, "");
    });
  }
}

test("edição local ou remoção durante confirmação em disco cancela captura e exportação", async (t) => {
  const h = comComparador(t, projetilTeste("a"));
  const pCap = h.figuras[0].botoes[0].onclick(), reqCap = h.pedidos.shift();
  const pExp = h.el("exportarImpacto").onclick(), reqExp = h.pedidos.shift();
  h.ctx.efeito.seed++;
  h.ctx.atualizarMarcador();
  reqCap.ok(resposta(JSON.stringify(projetilTeste("a"))));
  reqExp.ok(resposta(JSON.stringify(projetilTeste("a"))));
  await Promise.all([pCap, pExp]);
  conferirSemCaptura(h);
  assert.deepEqual(h.downloads, []);
  h.ctx.efeito.seed--;
  h.ctx.atualizarMarcador();
  const pCap2 = h.figuras[0].botoes[0].onclick(), reqCap2 = h.pedidos.shift();
  h.figuras[0].botoes[1].onclick();
  reqCap2.ok(resposta(JSON.stringify(h.ctx.efeito)));
  await pCap2;
  conferirSemCaptura(h);
});

test("criarVariante abre a variante criada, sincroniza #efeitos e limpa aviso ao trocar", async (t) => {
  const h = comComparador(t, presetImpacto("a"));
  const p = h.el("criarVariante").onclick();
  await esperar();
  responder(h, "/vfx/variante.json", "");
  await esperar();
  responder(h, "/vfx/", ["a.json", "variante.json"]);
  await esperar();
  responder(h, "/vfx/variante.json", { ...presetImpacto("a"), id: "variante" });
  await p;
  assert.equal(h.ctx.ARQUIVO, "variante.json");
  assert.equal(h.el("efeitos").value, "variante.json");
  assert.equal(h.el("varianteCriada").textContent, "Variante salva: variante");
  await abrirEfeito(h, presetImpacto("a"));
  assert.equal(h.el("varianteCriada").textContent, "");
});
