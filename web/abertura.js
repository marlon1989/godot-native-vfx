// Abertura de arquivo: a máquina de abrir(nome) (#12). Script clássico: lê e grava os globais de app.js (efeito, salvo, ARQUIVO, selecionada).

var geracao = 0; // #12: só a última recarga de abrir entrega o resultado (a de shaders usa geracaoShaders, em carga_shaders.js)
var emAbertura = null; // o abrir() que já gravou ARQUIVO e salvo e ainda não terminou: guarda os de antes (anterior)

// JSON inválido (ou recusado pelo runtime) mantém o efeito anterior e mostra o erro. Só a última requisição vale (#12):
// uma recarga superada não entrega texto, não mostra erro e não restaura o estado de antes.
async function abrir(nome) {
  var minha = ++geracao, anterior = { minha: minha, efeito: efeito, salvo: salvo, arquivo: ARQUIVO, selecionada: selecionada };
  try {
    var resp = await fetch("/vfx/" + nome, { cache: "no-store" });
    if (minha !== geracao) return;
    if (!resp.ok) throw new Error("HTTP " + resp.status);
    var texto = await resp.text();
    if (minha !== geracao) return;
    efeito = JSON.parse(texto);
    salvo = canonico(texto);
    ARQUIVO = nome;
    selecionada = -1;
    emAbertura = anterior; // até terminar: um irPara que superar este abrir devolve ARQUIVO e salvo de antes
    if (await aplicar(true)) {
      if (minha === geracao) { limparHistorico(); emAbertura = null; }
      return;
    }
  } catch (e) {
    if (minha === geracao) mostrar("vfx/" + nome + ": " + e.message);
  }
  if (minha !== geracao) return;
  efeito = anterior.efeito;
  salvo = anterior.salvo;
  ARQUIVO = anterior.arquivo;
  selecionada = anterior.selecionada;
  document.getElementById("efeitos").value = ARQUIVO;
  emAbertura = null;
}
