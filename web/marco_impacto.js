function presetImpacto(id) {
  return {
    id: id, duration: 60, seed: 17, color_space: "linear",
    camera: { position: [0, 2, 6], target: [0, 0, 0], fov: 50 },
    layers: [
      { type: "particles3d", name: "Clarão", amount: 1, life: 12, one_shot: true, explosiveness: 1,
        speed: { min: 0, max: 0 }, gravity: [0, 0, 0], color: [1, 0.72, 0.28, 0.9],
        alpha_curve: [[0, 1], [1, 0]], draw: { mesh: "quad", size: [1.7, 1.7] },
        material: { texture: "demo/Textures/Texture04.png", blend: "add", billboard: "particles" } },
      { type: "particles3d", name: "Faíscas", amount: 32, life: 42, one_shot: true, explosiveness: 1,
        speed: { min: 1, max: 5 }, gravity: [0, -5, 0], spread: 90, direction: [0, 1, 0],
        color: [1, 0.5, 0.16, 1], alpha_curve: [[0, 1], [1, 0]],
        draw: { mesh: "quad", size: [0.13, 0.13] }, material: { blend: "add", billboard: "particles" } },
    ],
  };
}

function presetProjetil(id) {
  return {
    id: id, duration: 96, seed: 17, color_space: "linear",
    camera: { position: [2.4, 2.6, 8], target: [2.4, 0, 0], fov: 50 },
    motion: { velocity: [6, 0, 0] },
    layers: [
      { type: "particles3d", name: "Clarão de disparo", start: 0, end: 12, follow: false, amount: 1, life: 12,
        one_shot: true, explosiveness: 1, speed: { min: 0, max: 0 }, gravity: [0, 0, 0],
        color: [1, 0.72, 0.28, 0.9], alpha_curve: [[0, 1], [1, 0]], draw: { mesh: "quad", size: [1.7, 1.7] },
        material: { texture: "demo/Textures/Texture04.png", blend: "add", billboard: "particles" } },
      { type: "particles3d", name: "Núcleo", start: 0, end: 48, follow: true, local_coords: true, amount: 16,
        life: 12, speed: { min: 0.1, max: 0.5 }, gravity: [0, 0, 0], spread: 180,
        color: [1, 0.85, 0.35, 1], alpha_curve: [[0, 1], [1, 0]], draw: { mesh: "quad", size: [0.65, 0.65] },
        material: { texture: "demo/Textures/Texture04.png", blend: "add", billboard: "particles" } },
      { type: "trail3d", name: "Rastro", start: 0, end: 48, follow: true, length: 18, billboard: true,
        texture: "demo/Textures/Beam01.png", curve: [[0, 0.4], [1, 0]],
        color_ramp: [[0, [1, 0.82, 0.4, 1]], [1, [1, 0.4, 0.1, 0]]] },
      { type: "particles3d", name: "Impacto", start: 48, end: 96, follow: false,
        transform: [1, 0, 0, 0, 1, 0, 0, 0, 1, 4.8, 0, 0], amount: 1, life: 48,
        one_shot: true, explosiveness: 1, speed: { min: 0, max: 0 }, gravity: [0, 0, 0],
        color: [1, 0.65, 0.22, 1], alpha_curve: [[0, 1], [1, 0]], draw: { mesh: "quad", size: [2.2, 2.2] },
        material: { texture: "demo/Textures/Texture04.png", blend: "add", billboard: "particles" } },
    ],
  };
}

var varianteSalva = null;

function definirVarianteSalva(arquivo, nome) {
  varianteSalva = arquivo ? { arquivo: arquivo, nome: nome } : null;
  var aviso = document.getElementById("varianteCriada");
  if (aviso) aviso.textContent = varianteSalva ? "Variante salva: " + nome : "";
}

async function gravarVariante(arquivo, copia, ctx) {
  var resp = await fetch("/vfx/" + arquivo, {
    method: "PUT", headers: { "If-None-Match": "*" }, body: serializar(copia) + "\n",
  });
  if (!mesmoContexto(ctx.minha, ctx.doc, ctx.ativo)) return false;
  if (resp.status === 412) { mostrar("Já existe uma variante com esse nome"); return false; }
  if (!resp.ok) throw new Error("HTTP " + resp.status);
  await listarEfeitos();
  return mesmoContexto(ctx.minha, ctx.doc, ctx.ativo);
}

async function criarVarianteImpacto() {
  if (acoesBloqueadas()) return;
  var nome = prompt("Nome da variante");
  if (nome === null) return;
  if (!NOME_VALIDO.test(nome)) return mostrar("Nome de variante inválido");
  var arquivo = nome + ".json", ctx = { minha: geracao, doc: documento, ativo: ARQUIVO };
  varianteEmVoo++;
  atualizarMarcador();
  try {
    if (typeof fecharEdicaoViva === "function") fecharEdicaoViva();
    if (typeof filaDeEdicoes !== "undefined") await filaDeEdicoes;
    if (!mesmoContexto(ctx.minha, ctx.doc, ctx.ativo)) return;
    if (!await gravarVariante(arquivo, { ...efeito, id: nome }, ctx)) return;
    await abrir(arquivo);
    if (ARQUIVO === arquivo) { mostrar(""); definirVarianteSalva(arquivo, nome); }
  } catch (e) {
    if (mesmoContexto(ctx.minha, ctx.doc, ctx.ativo)) mostrar("Criar variante: " + e.message);
  } finally {
    varianteEmVoo--;
    atualizarMarcador();
  }
}

function perfilImpacto(ef) {
  return serializar({ duration: ef.duration, seed: ef.seed, camera: ef.camera || null });
}

function opcoesImpacto(pasta) {
  if (!/^(?:[A-Za-z0-9_-]+\/)*[A-Za-z0-9_-]+$/.test(pasta)) {
    throw new Error("Use uma pasta relativa a res://, com letras, números, hífens ou sublinhados");
  }
  return { paraJogo: true, prefixoRes: "res://" + pasta + "/" };
}

function destinoImpacto() {
  return document.getElementById("destinoImpacto").value.trim() || "vfx/" + efeito.id;
}

function atualizarMarcoImpacto() {
  if (varianteSalva && ARQUIVO !== varianteSalva.arquivo) definirVarianteSalva(null, "");
  var ativo = document.getElementById("arquivoAtivoImpacto");
  if (ativo) ativo.textContent = ARQUIVO ? "Arquivo ativo: " + ARQUIVO : "Sem arquivo ativo";
  var estado = document.getElementById("estadoImpacto"), botao = document.getElementById("exportarImpacto");
  if (!estado || !botao || !comparadorImpacto()) return;
  atualizarComparacaoImpacto();
  var bloqueado = acoesBloqueadas(), precisaSalvar = ehProjetil() && naoSalvo();
  atualizarEstadoBotoesComparador(bloqueado, precisaSalvar);
  botao.disabled = true;
  if (!efeito) { estado.textContent = "Abra um efeito para exportar"; return; }
  if (bloqueado) { estado.textContent = "Aguarde a operação em andamento"; return; }
  if (precisaSalvar) { estado.textContent = "Salve o projétil antes de exportar"; return; }
  var pasta = destinoImpacto();
  document.getElementById("destinoImpacto").placeholder = "vfx/" + efeito.id;
  try {
    var opcoes = opcoesImpacto(pasta);
    GodotExportZip.prepararGodot(efeito, lerAssetRuntime, opcoes);
    estado.textContent = "Pronto para exportar. Extraia o ZIP em " + opcoes.prefixoRes;
    botao.disabled = false;
  } catch (e) { estado.textContent = e.message; }
}

function ligarMarcoImpacto() {
  if (!comparadorImpacto()) return;
  document.getElementById("novoImpacto").onclick = function () { return novo(presetImpacto); };
  var btnProjetil = document.getElementById("novoProjetil");
  if (btnProjetil) btnProjetil.onclick = function () { return novo(presetProjetil); };
  document.getElementById("criarVariante").onclick = criarVarianteImpacto;
  document.getElementById("exportarImpacto").onclick = exportarImpacto;
  document.getElementById("destinoImpacto").oninput = atualizarMarcoImpacto;
  comparacoesPorModo.impacto.forEach(function (_, i) {
    var botoes = document.getElementById("comparacao" + i).querySelectorAll("button");
    botoes[0].onclick = function () { return capturarComparacaoImpacto(i); };
    botoes[1].onclick = function () { return removerComparacaoImpacto(i); };
  });
  atualizarMarcoImpacto();
}

function comparadorImpacto() {
  var painel = document.getElementById("compararImpacto");
  return painel && typeof painel.querySelectorAll === "function";
}

if (typeof module !== "undefined") module.exports = { presetImpacto, presetProjetil, perfilImpacto, opcoesImpacto };
