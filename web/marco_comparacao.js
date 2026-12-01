var comparacoesPorModo = { impacto: [null, null, null], projetil: [null, null, null] };
var capturaSeq = 0, conferenciaSeq = 0, varianteEmVoo = 0;
var capturaPedidoPorSlot = [0, 0, 0];

function modoComparador() {
  return efeito && efeito.duration === 96 ? "projetil" : "impacto";
}

function ehProjetil() {
  return modoComparador() === "projetil";
}

function acoesBloqueadas() {
  if (!efeito || !ARQUIVO) return true;
  if (trocasEmVoo > 0 || aberturasEmVoo > 0 || novosEmVoo > 0 || salvandoEmVoo > 0 || varianteEmVoo > 0) return true;
  return vivasEmVoo !== null || emAbertura !== null || gravacaoFalhou;
}

function mesmoContexto(minha, doc, arquivo) {
  return minha === geracao && doc === documento && arquivo === ARQUIVO;
}

function atualizarLinhaComparacao(tira, i) {
  var linha = document.getElementById("comparacao" + i);
  var img = linha.querySelector("img");
  if (tira) {
    if (img.src !== tira.url) img.src = tira.url;
  } else {
    img.removeAttribute("src");
  }
  var atual = tira && tira.arquivo === ARQUIVO;
  var antiga = tira && (atual ? serializar(efeito) !== tira.texto : tira.desatualizada);
  linha.querySelector("figcaption").textContent = tira ? tira.arquivo + (antiga ? " · desatualizada" : "") : "Sem captura";
}

function atualizarComparacaoImpacto() {
  comparacoesPorModo[modoComparador()].forEach(atualizarLinhaComparacao);
}

function atualizarEstadoBotoesComparador(bloqueado, precisaSalvar) {
  var criar = document.getElementById("criarVariante");
  if (criar) criar.disabled = bloqueado;
  comparacoesPorModo.impacto.forEach(function (_, i) {
    var pos = document.getElementById("comparacao" + i);
    var botoes = pos ? pos.querySelectorAll("button") : [];
    if (botoes[0]) botoes[0].disabled = bloqueado || precisaSalvar;
    if (botoes[1]) botoes[1].disabled = bloqueado;
  });
}

function coletarTirasDoArquivo(arquivo, seq) {
  var itens = [];
  ["impacto", "projetil"].forEach(function (modo) {
    comparacoesPorModo[modo].forEach(function (tira, i) {
      if (!tira || tira.arquivo !== arquivo) return;
      tira.ultimaConferencia = seq;
      itens.push({ modo: modo, indice: i, id: tira.id });
    });
  });
  return itens;
}

function aplicarConferenciaTiras(itens, seq, erro, texto) {
  itens.forEach(function (it) {
    var tira = comparacoesPorModo[it.modo][it.indice];
    if (!tira || tira.id !== it.id || tira.ultimaConferencia > seq) return;
    tira.desatualizada = erro ? true : tira.texto !== texto;
  });
  atualizarComparacaoImpacto();
}

async function conferirComparacaoImpacto(arquivo) {
  var seq = ++conferenciaSeq;
  var itens = coletarTirasDoArquivo(arquivo, seq);
  if (!itens.length) return;
  try {
    var texto = canonico(JSON.stringify(await buscarJson("/vfx/" + arquivo)));
    aplicarConferenciaTiras(itens, seq, false, texto);
  } catch {
    aplicarConferenciaTiras(itens, seq, true, "");
  }
}

async function confirmarDiscoAtivo(arquivo, textoAtivo) {
  try {
    var resp = await fetch("/vfx/" + arquivo, { cache: "no-store" });
    if (!resp.ok) return { ok: false, erro: "vfx/" + arquivo + " indisponível em disco (HTTP " + resp.status + ")" };
    var texto = canonico(await resp.text());
    if (texto !== textoAtivo) {
      return { ok: false, erro: "vfx/" + arquivo + " mudou em disco; salve ou reabra antes de continuar" };
    }
    return { ok: true };
  } catch (e) {
    return { ok: false, erro: "vfx/" + arquivo + " em disco: " + e.message };
  }
}

function gravarTiraComparacao(conjunto, i, perfil, url) {
  if (conjunto[i]) URL.revokeObjectURL(conjunto[i].url);
  conjunto[i] = {
    id: ++capturaSeq, arquivo: ARQUIVO, texto: serializar(efeito),
    perfil: perfil, url: url, desatualizada: naoSalvo(), ultimaConferencia: 0,
  };
  document.getElementById("comparacao" + i).querySelector("img").src = url;
  atualizarComparacaoImpacto();
  mostrar("");
}

async function capturarComparacaoImpacto(i) {
  if (acoesBloqueadas()) return;
  var modo = modoComparador(), duracao = modo === "projetil" ? 96 : 60, passo = modo === "projetil" ? 8 : 12;
  if (modo === "projetil" && naoSalvo()) return mostrar("Salve o projétil antes de capturar");
  var perfil = perfilImpacto(efeito), conjunto = comparacoesPorModo[modo];
  var outra = conjunto.find(function (tira, j) { return i !== j && tira; });
  if (efeito.duration !== duracao || (outra && outra.perfil !== perfil)) {
    return mostrar("Comparação exige " + duracao + " quadros e a mesma câmera e seed das outras tiras");
  }
  if (modo === "projetil") {
    var seq = ++capturaSeq, minha = geracao, doc = documento, arquivo = ARQUIVO, textoConfirmado = serializar(efeito);
    capturaPedidoPorSlot[i] = seq;
    var disco = await confirmarDiscoAtivo(arquivo, textoConfirmado);
    if (!mesmoContexto(minha, doc, arquivo) || capturaPedidoPorSlot[i] !== seq) return;
    if (acoesBloqueadas() || naoSalvo() || serializar(efeito) !== textoConfirmado) return;
    if (!disco.ok) return mostrar(disco.erro);
  }
  var tamanho = Module.ccall("vfx_capture_strip", "number", ["number", "number"], [passo, 0]);
  if (!tamanho) return mostrar("Captura da variante falhou");
  var ptr = Module.ccall("vfx_strip_png", "number", [], []);
  var url = URL.createObjectURL(new Blob([Module.HEAPU8.slice(ptr, ptr + tamanho)], { type: "image/png" }));
  gravarTiraComparacao(conjunto, i, perfil, url);
}

function removerComparacaoImpacto(i) {
  if (acoesBloqueadas()) return;
  capturaPedidoPorSlot[i] = ++capturaSeq;
  var conjunto = comparacoesPorModo[modoComparador()], tira = conjunto[i];
  if (!tira) return;
  URL.revokeObjectURL(tira.url);
  document.getElementById("comparacao" + i).querySelector("img").removeAttribute("src");
  conjunto[i] = null;
  atualizarComparacaoImpacto();
}

async function exportarImpacto() {
  if (acoesBloqueadas()) return;
  if (ehProjetil()) {
    if (naoSalvo()) return mostrar("Salve o projétil antes de exportar");
    var minha = geracao, doc = documento, arquivo = ARQUIVO, textoConfirmado = serializar(efeito);
    var disco = await confirmarDiscoAtivo(arquivo, textoConfirmado);
    if (!mesmoContexto(minha, doc, arquivo)) return;
    if (acoesBloqueadas() || naoSalvo() || serializar(efeito) !== textoConfirmado) return;
    if (!disco.ok) return mostrar(disco.erro);
  }
  try {
    var pacote = GodotExportZip.empacotarGodot(efeito, lerAssetRuntime, opcoesImpacto(destinoImpacto()));
    baixarBytes(pacote.nome, pacote.bytes, "application/zip");
  } catch (e) { mostrar("Exportar para jogo: " + e.message); }
}
