var geracao = 0;
var emAbertura = null;
var documento = 0;

async function abrir(nome) {
  var abrindo = emAbertura;
  var minha = ++geracao, de = abrindo || { efeito: efeito, salvo: salvo, arquivo: ARQUIVO, selecionada: selecionada, documento: documento };
  var anterior = { ...de, minha: minha };
  try {
    var resp = await fetch("/vfx/" + nome, { cache: "no-store" });
    if (minha !== geracao) return;
    if (!resp.ok) throw new Error("HTTP " + resp.status);
    var texto = await resp.text();
    if (minha !== geracao) return;
    efeito = JSON.parse(texto);
    ++documento;
    salvo = canonico(texto);
    ARQUIVO = nome;
    selecionada = -1;
    emAbertura = anterior;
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

async function restaurarAbertura(anterior, reaplicar) {
  var motivo = ultimoErro;
  efeito = anterior.efeito;
  salvo = anterior.salvo;
  ARQUIVO = anterior.arquivo;
  selecionada = anterior.selecionada;
  documento = anterior.documento;
  document.getElementById("efeitos").value = ARQUIVO;
  emAbertura = null;
  if (typeof atualizarBotoesHistorico === "function") atualizarBotoesHistorico();
  if (reaplicar) await restaurarPainel(anterior.minha, motivo);
}
