var comparacoesImpacto = [null, null, null];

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

async function criarVarianteImpacto() {
  if (!efeito || trocasEmVoo || vivasEmVoo) return;
  var nome = prompt("Nome da variante");
  if (nome === null) return;
  if (!NOME_VALIDO.test(nome)) return mostrar("Nome de variante inválido");
  var arquivo = nome + ".json", copia = { ...efeito, id: nome };
  try {
    var resp = await fetch("/vfx/" + arquivo, {
      method: "PUT", headers: { "If-None-Match": "*" }, body: serializar(copia) + "\n",
    });
    if (resp.status === 412) return mostrar("Já existe uma variante com esse nome");
    if (!resp.ok) throw new Error("HTTP " + resp.status);
    await listarEfeitos();
    mostrar("");
    document.getElementById("varianteCriada").textContent = "Variante salva: " + nome;
  } catch (e) {
    mostrar("Criar variante: " + e.message);
  }
}

function perfilImpacto(ef) {
  return serializar({ duration: ef.duration, seed: ef.seed, camera: ef.camera || null });
}

function atualizarComparacaoImpacto() {
  comparacoesImpacto.forEach(function (tira, i) {
    var linha = document.getElementById("comparacao" + i);
    var atual = tira && tira.arquivo === ARQUIVO;
    var antiga = tira && (atual ? serializar(efeito) !== tira.texto : tira.desatualizada);
    linha.querySelector("figcaption").textContent = tira ? tira.arquivo + (antiga ? " · desatualizada" : "") : "Sem captura";
  });
}

async function conferirComparacaoImpacto(arquivo) {
  var tiras = comparacoesImpacto.filter(function (tira) { return tira && tira.arquivo === arquivo; });
  if (!tiras.length) return;
  try {
    var texto = canonico(JSON.stringify(await buscarJson("/vfx/" + arquivo)));
    tiras.forEach(function (tira) { tira.desatualizada = tira.texto !== texto; });
  } catch {
    tiras.forEach(function (tira) { tira.desatualizada = true; });
  }
  atualizarComparacaoImpacto();
}

function capturarComparacaoImpacto(i) {
  if (!efeito || trocasEmVoo || vivasEmVoo) return;
  var perfil = perfilImpacto(efeito);
  var outra = comparacoesImpacto.find(function (tira, j) { return i !== j && tira; });
  if (efeito.duration !== 60 || (outra && outra.perfil !== perfil)) {
    return mostrar("Comparação exige 60 quadros e a mesma câmera e seed das outras tiras");
  }
  var tamanho = Module.ccall("vfx_capture_strip", "number", ["number", "number"], [12, 0]);
  if (!tamanho) return mostrar("Captura da variante falhou");
  var ptr = Module.ccall("vfx_strip_png", "number", [], []);
  var url = URL.createObjectURL(new Blob([Module.HEAPU8.slice(ptr, ptr + tamanho)], { type: "image/png" }));
  var img = document.getElementById("comparacao" + i).querySelector("img");
  if (comparacoesImpacto[i]) URL.revokeObjectURL(comparacoesImpacto[i].url);
  comparacoesImpacto[i] = { arquivo: ARQUIVO, texto: serializar(efeito), perfil: perfil, url: url, desatualizada: naoSalvo() };
  img.src = url;
  atualizarComparacaoImpacto();
  mostrar("");
}

function removerComparacaoImpacto(i) {
  var tira = comparacoesImpacto[i];
  if (!tira) return;
  URL.revokeObjectURL(tira.url);
  document.getElementById("comparacao" + i).querySelector("img").removeAttribute("src");
  comparacoesImpacto[i] = null;
  atualizarComparacaoImpacto();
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
  var estado = document.getElementById("estadoImpacto"), botao = document.getElementById("exportarImpacto");
  if (!estado || !botao || !comparadorImpacto()) return;
  atualizarComparacaoImpacto();
  botao.disabled = true;
  if (!efeito) { estado.textContent = "Abra um efeito para exportar"; return; }
  var pasta = destinoImpacto();
  document.getElementById("destinoImpacto").placeholder = "vfx/" + efeito.id;
  try {
    var opcoes = opcoesImpacto(pasta);
    GodotExportZip.prepararGodot(efeito, lerAssetRuntime, opcoes);
    estado.textContent = "Pronto para exportar. Extraia o ZIP em " + opcoes.prefixoRes;
    botao.disabled = false;
  } catch (e) { estado.textContent = e.message; }
}

function exportarImpacto() {
  if (!efeito || trocasEmVoo || vivasEmVoo) return;
  try {
    var pacote = GodotExportZip.empacotarGodot(efeito, lerAssetRuntime, opcoesImpacto(destinoImpacto()));
    baixarBytes(pacote.nome, pacote.bytes, "application/zip");
  } catch (e) { mostrar("Exportar para jogo: " + e.message); }
}

function ligarMarcoImpacto() {
  if (!comparadorImpacto()) return;
  document.getElementById("novoImpacto").onclick = function () { return novo(presetImpacto); };
  document.getElementById("criarVariante").onclick = criarVarianteImpacto;
  document.getElementById("exportarImpacto").onclick = exportarImpacto;
  document.getElementById("destinoImpacto").oninput = atualizarMarcoImpacto;
  comparacoesImpacto.forEach(function (_, i) {
    var posicao = document.getElementById("comparacao" + i);
    var botoes = posicao.querySelectorAll("button");
    botoes[0].onclick = function () { capturarComparacaoImpacto(i); };
    botoes[1].onclick = function () { removerComparacaoImpacto(i); };
  });
  atualizarMarcoImpacto();
}

function comparadorImpacto() {
  var painel = document.getElementById("compararImpacto");
  return painel && typeof painel.querySelectorAll === "function";
}

if (typeof module !== "undefined") module.exports = { presetImpacto, perfilImpacto, opcoesImpacto };
