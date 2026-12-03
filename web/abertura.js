var geracao = 0;
var navegacao = 0;
var emAbertura = null;
var documento = 0;
var aberturasEmVoo = 0;
var etagSalvo = null;
var avisoDispensado = null;
var erroAtualEhRuntime = false;

function exibirErroRuntime(msg) {
  if (!msg) {
    avisoDispensado = null;
    if (erroAtualEhRuntime) mostrar("");
    return;
  }
  if (ultimoErro && !erroAtualEhRuntime) return;
  if (avisoDispensado && avisoDispensado.doc === documento && avisoDispensado.msg === msg) return;
  if (ultimoErro !== msg) {
    mostrar(msg);
    erroAtualEhRuntime = true;
  }
}

function dispensarAvisoRuntime() {
  if (erroAtualEhRuntime && ultimoErro) avisoDispensado = { doc: documento, msg: ultimoErro };
}

function sincronizarAvisoRuntime() {
  if (typeof Module !== "undefined" && Module && typeof Module.ccall === "function") {
    exibirErroRuntime(erroDoRuntime());
  }
}

function sincronizarSeletorEfeitos() {
  var sel = document.getElementById("efeitos");
  if (sel) sel.value = ARQUIVO;
}

function lerEtag(resp) {
  return resp && resp.headers && typeof resp.headers.get === "function" ? resp.headers.get("ETag") : null;
}

function capturarEstadoDocumento() {
  return {
    efeito: efeito, salvo: salvo, etagSalvo: etagSalvo, arquivo: ARQUIVO, selecionada: selecionada,
    documento: documento, gravacaoFalhou: typeof gravacaoFalhou === "boolean" ? gravacaoFalhou : false,
  };
}

function restaurarEstadoDocumento(snap) {
  efeito = snap.efeito;
  salvo = snap.salvo;
  etagSalvo = snap.etagSalvo || null;
  ARQUIVO = snap.arquivo;
  selecionada = snap.selecionada;
  documento = snap.documento;
  gravacaoFalhou = !!snap.gravacaoFalhou;
  sincronizarSeletorEfeitos();
}

function cabecalhosDeSalvar() {
  if (etagSalvo) return { "If-Match": etagSalvo };
  if (!salvo) return { "If-None-Match": "*" };
  return {};
}

function salvarBloqueado() {
  return trocasEmVoo > 0 || aberturasEmVoo > 0 || novosEmVoo > 0 || salvandoEmVoo > 0 ||
    (typeof varianteEmVoo === "number" && varianteEmVoo > 0) ||
    (typeof vivasEmVoo !== "undefined" && vivasEmVoo !== null);
}

function aplicarDadosAbertura(nome, resp, texto, anterior) {
  efeito = JSON.parse(texto);
  ++documento;
  gravacaoFalhou = false;
  salvo = canonico(texto);
  etagSalvo = lerEtag(resp);
  ARQUIVO = nome;
  selecionada = -1;
  emAbertura = anterior;
  sincronizarSeletorEfeitos();
}

async function executarAbertura(nome, minha, anterior, abrindo) {
  try {
    var resp = await fetch("/vfx/" + nome, { cache: "no-store" });
    if (minha !== geracao) return;
    if (resp.status === 404 && nome === anterior.arquivo) {
      restaurarEstadoDocumento({ ...anterior, salvo: "", etagSalvo: null, gravacaoFalhou: false });
      emAbertura = null;
      return mostrar("vfx/" + nome + " foi removido em disco; salve novamente para recriar");
    }
    if (!resp.ok) throw new Error("HTTP " + resp.status);
    var texto = await resp.text();
    if (minha !== geracao) return;
    aplicarDadosAbertura(nome, resp, texto, anterior);
    if (await aplicarTroca()) {
      if (minha !== geracao) return;
      limparTira();
      limparHistorico();
      emAbertura = null;
      return sincronizarCameraDoEfeito();
    }
  } catch (e) {
    if (minha === geracao) mostrar("vfx/" + nome + ": " + e.message);
  }
  if (minha === geracao) await restaurarAbertura(anterior, abrindo !== null);
}

async function abrir(nome, porDisco) {
  var abrindo = emAbertura;
  if (!porDisco) navegacao++;
  var minha = ++geracao, de = abrindo || capturarEstadoDocumento();
  var anterior = { ...de, minha: minha };
  aberturasEmVoo++;
  if (typeof atualizarMarcador === "function") atualizarMarcador();
  try {
    await executarAbertura(nome, minha, anterior, abrindo);
  } finally {
    aberturasEmVoo--;
    if (typeof atualizarMarcador === "function") atualizarMarcador();
  }
}

async function restaurarAbertura(anterior, reaplicar) {
  var motivo = ultimoErro;
  restaurarEstadoDocumento(anterior);
  emAbertura = null;
  if (typeof atualizarBotoesHistorico === "function") atualizarBotoesHistorico();
  if (reaplicar) await restaurarPainel(anterior.minha, motivo);
}
