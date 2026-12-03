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

function sorteioDeVida(seed, indice, sorteiosPorParticula) {
  var estado = (seed ^ Math.imul(indice + 1, 0x9e3779b9)) || 1;
  function proximo() {
    estado ^= estado << 13;
    estado ^= estado >>> 17;
    estado ^= estado << 5;
    return (estado >>> 8) / 16777216;
  }
  return function () {
    var vida = proximo();
    for (var i = 1; i < sorteiosPorParticula; i++) proximo();
    return vida;
  };
}

function simularParticulas2d(c, seed, indice) {
  var f = Math.fround, sortear = sorteioDeVida(seed, indice, 5);
  var max = f(c.life.max ?? c.life), min = f(c.life.min ?? max);
  var variacao = f(max - min), capacidade = c.max_particles ?? 256;
  var incremento = f(f(c.rate || 0) * f(1 / 60)), acumulado = 0, mortes = [];
  return function (decorrido) {
    mortes = mortes.filter(fim => fim > decorrido);
    acumulado = f(acumulado + incremento);
    var emissoes = Math.floor(acumulado);
    acumulado -= emissoes;
    if (decorrido === 0) emissoes += c.burst || 0;
    var novas = Math.min(emissoes, capacidade - mortes.length);
    for (var i = 0; i < novas; i++) {
      var vida = f(min + f(variacao * sortear()));
      mortes.push(decorrido + Math.ceil(vida));
    }
    return mortes.length > 0;
  };
}

function faseDeEmissao3d(x) {
  x = Math.imul((x >>> 16) ^ x, 0x45d9f3b);
  x = Math.imul((x >>> 16) ^ x, 0x45d9f3b);
  return (((x >>> 16) ^ x) & 0xffff) / 65536;
}

function idadeAoNascer3d(c, slot, decorrido, quantidade) {
  var f = Math.fround, explosividade = f(c.explosiveness || 0);
  if (c.randomness > 0 && explosividade < 1) {
    var ciclo = Math.floor(decorrido / c.life);
    if (slot * c.life > (decorrido % c.life) * quantidade) ciclo--;
    var fase = faseDeEmissao3d(ciclo * quantidade + slot);
    slot = f(slot + f(f(c.randomness) * fase));
  }
  var instante = f(f(f(slot * c.life) * f(1 - explosividade)) / quantidade);
  var nascimento = Math.ceil(instante);
  if (decorrido < nascimento || (decorrido - nascimento) % c.life !== 0) return -1;
  if (c.one_shot && (decorrido !== nascimento || (instante > 0 && instante >= c.life - 1))) return -1;
  return f(nascimento - instante);
}

function simularParticulas3d(c, seed, indice) {
  var f = Math.fround, quantidade = c.amount ?? 8, variacao = f(c.life_random || 0);
  var sortear = sorteioDeVida(c.seed ?? seed, c.seed === undefined ? indice : 0, 12);
  var idades = new Float32Array(quantidade), vidas = new Float32Array(quantidade);
  return function (decorrido) {
    var vivas = false;
    for (var slot = 0; slot < quantidade; slot++) {
      var idade = idadeAoNascer3d(c, slot, decorrido, quantidade);
      if (idade >= 0) {
        idades[slot] = idade;
        vidas[slot] = f(c.life * f(1 - f(sortear() * variacao)));
      } else {
        idades[slot]++;
      }
      if (idades[slot] < vidas[slot]) vivas = true;
    }
    return vivas && (!c.start || decorrido > 0);
  };
}

function quadroDeParticulas(inicio, fim, passo, simular) {
  var primeiro = -1;
  for (var q = inicio; q < fim; q++) {
    if (!simular(q - inicio)) continue;
    if (q % passo === 0) return -1;
    if (primeiro < 0) primeiro = q;
  }
  return primeiro;
}

function quadroDescoberto(ef, indice, passo, duracao) {
  var c = ef.layers[indice], inicio = Math.max(0, Math.floor(c.start || 0));
  var limite = c.end > 0 ? Math.min(c.end, duracao) : duracao;
  if (c.type === "particles") return quadroDeParticulas(inicio, limite, passo, simularParticulas2d(c, ef.seed, indice));
  if (c.type === "particles3d") return quadroDeParticulas(inicio, limite, passo, simularParticulas3d(c, ef.seed, indice));
  var calcularFim = typeof fimDaCamada === "function" ? fimDaCamada : require("./timeline.js").fimDaCamada;
  var fim = calcularFim({ ...c, start: inicio, end: limite }, duracao);
  if (c.type === "trail" || c.type === "trail3d") inicio++;
  if (inicio >= fim || Math.ceil(inicio / passo) * passo < fim) return -1;
  return inicio;
}

function quadrosComparacao(ef, passo, duracao) {
  if (duracao < 1 || passo < 1) return [];
  var quadros = new Set();
  for (var q = 0; q < duracao; q += passo) quadros.add(q);
  for (var i = 0; i < (ef?.layers?.length || 0); i++) {
    var alvo = quadroDescoberto(ef, i, passo, duracao);
    if (alvo >= 0) quadros.add(alvo);
  }
  return Array.from(quadros).sort((a, b) => a - b);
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
  var quadros = quadrosComparacao(efeito, passo, duracao);
  var tamanho = quadros.length > Math.ceil(duracao / passo)
    ? Module.ccall("vfx_capture_frames", "number", ["string", "number"], [quadros.join(","), 0])
    : Module.ccall("vfx_capture_strip", "number", ["number", "number"], [passo, 0]);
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

if (typeof module !== "undefined") module.exports = { quadrosComparacao: quadrosComparacao };
