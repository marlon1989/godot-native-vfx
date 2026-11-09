// Abertura de arquivo: a máquina de abrir(nome) (#12). Script clássico: lê e grava os globais de app.js (efeito, salvo, ARQUIVO, selecionada).

var geracao = 0; // #12: só a última recarga de abrir entrega o resultado (a de shaders usa geracaoShaders, em carga_shaders.js)
var emAbertura = null; // o abrir() que já gravou ARQUIVO e salvo e ainda não terminou: guarda os de antes (anterior)
var documento = 0; // sobe quando abrir troca o efeito; uma edição na fila de outro documento é descartada (fila.js)

// JSON inválido (ou recusado pelo runtime) mantém o efeito anterior e mostra o erro. Só a última requisição vale (#12):
// uma recarga superada não entrega texto, não mostra erro e não restaura o estado de antes.
async function abrir(nome) {
  var abrindo = emAbertura; // um abrir ainda em voo (também o superado por um irPara em voo): quem termina ou falha o zera; novo() o zera ao superar; o irPara mais novo também, ao terminar
  var minha = ++geracao, de = abrindo || { efeito: efeito, salvo: salvo, arquivo: ARQUIVO, selecionada: selecionada };
  var anterior = { minha: minha, efeito: de.efeito, salvo: de.salvo, arquivo: de.arquivo, selecionada: de.selecionada };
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
    emAbertura = anterior; // até terminar: um irPara que superar este abrir devolve ARQUIVO e salvo de antes
    if (await aplicarTroca()) {
      if (minha === geracao) { limparHistorico(); emAbertura = null; }
      return;
    }
  } catch (e) {
    if (minha === geracao) mostrar("vfx/" + nome + ": " + e.message);
  }
  if (minha !== geracao) return;
  await restaurarAbertura(anterior, abrindo !== null);
}

// Volta ao efeito de antes de um abrir que falhou. Com um abrir superado em voo (reaplicar), o runtime pode estar com o
// efeito dele: o de antes volta ao runtime, e o motivo fica na barra depois do restauro (como irPara).
async function restaurarAbertura(anterior, reaplicar) {
  var motivo = barraDeErro.textContent;
  efeito = anterior.efeito;
  salvo = anterior.salvo;
  ARQUIVO = anterior.arquivo;
  selecionada = anterior.selecionada;
  document.getElementById("efeitos").value = ARQUIVO;
  emAbertura = null;
  if (!reaplicar) return;
  var restaurou = await aplicar(true).catch(function () { return false; }); // se deu certo, aplicar já refez o painel
  if (anterior.minha !== geracao) return; // superado durante o restauro: o mais novo decide o painel e a barra
  if (!restaurou) remontarPainel(); // o painel de antes já não vale (mesmo se o restauro falhou): a guarda não pode travar as edições
  mostrar(motivo);
}
