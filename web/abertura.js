var geracao = 0;
var navegacao = 0;
var emAbertura = null;
var documento = 0;
var aberturasEmVoo = 0;

function sincronizarSeletorEfeitos() {
  var sel = document.getElementById("efeitos");
  if (sel) sel.value = ARQUIVO;
}

async function executarAbertura(nome, minha, anterior, abrindo) {
  try {
    var resp = await fetch("/vfx/" + nome, { cache: "no-store" });
    if (minha !== geracao) return;
    if (!resp.ok) throw new Error("HTTP " + resp.status);
    var texto = await resp.text();
    if (minha !== geracao) return;
    efeito = JSON.parse(texto);
    ++documento;
    gravacaoFalhou = false;
    salvo = canonico(texto);
    ARQUIVO = nome;
    selecionada = -1;
    emAbertura = anterior;
    sincronizarSeletorEfeitos();
    if (await aplicarTroca()) {
      if (minha !== geracao) return;
      limparTira();
      limparHistorico();
      emAbertura = null;
      sincronizarCameraDoEfeito();
      return;
    }
  } catch (e) {
    if (minha === geracao) mostrar("vfx/" + nome + ": " + e.message);
  }
  if (minha !== geracao) return;
  await restaurarAbertura(anterior, abrindo !== null);
}

async function abrir(nome, porDisco) {
  var abrindo = emAbertura;
  if (!porDisco) navegacao++;
  var minha = ++geracao, de = abrindo || {
    efeito: efeito, salvo: salvo, arquivo: ARQUIVO, selecionada: selecionada,
    documento: documento, gravacaoFalhou: typeof gravacaoFalhou === "boolean" ? gravacaoFalhou : false,
  };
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
  efeito = anterior.efeito;
  salvo = anterior.salvo;
  ARQUIVO = anterior.arquivo;
  selecionada = anterior.selecionada;
  documento = anterior.documento;
  gravacaoFalhou = !!anterior.gravacaoFalhou;
  document.getElementById("efeitos").value = ARQUIVO;
  emAbertura = null;
  if (typeof atualizarBotoesHistorico === "function") atualizarBotoesHistorico();
  if (reaplicar) await restaurarPainel(anterior.minha, motivo);
}
