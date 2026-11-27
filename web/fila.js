var filaDeEdicoes = Promise.resolve();
var vivasEmVoo = null;

function mudar(mudanca, completo, pilha) {
  if (efeitoDoPainel && efeito !== efeitoDoPainel) return Promise.resolve();
  var doc = documento;
  var vez = filaDeEdicoes.then(function () { return mudarAgora(mudanca, completo, pilha, doc); });
  filaDeEdicoes = vez.catch(function () {});
  return vez;
}

function limparVivas() {
  vivasEmVoo = null;
  if (typeof atualizarMarcador === "function") atualizarMarcador();
}

async function mudarAgora(mudanca, completo, pilha, doc) {
  if (doc !== documento) return;
  var minha = geracao, opcoes = { preservarFoco: true };
  var antes = JSON.stringify(efeito), selAntes = selecionada, motivo, base;
  vivasEmVoo = [];
  if (typeof atualizarMarcador === "function") atualizarMarcador();
  try {
    mudanca();
    base = pendente;
    if (await aplicar(completo, opcoes)) {
      if (pilha && doc === documento) empilharEstado(historico, antes);
      limparVivas();
      return;
    }
    motivo = ultimoErro;
  } catch (e) {
    motivo = e.message;
  }
  if (doc !== documento || minha !== geracao) { limparVivas(); return; }
  efeito = JSON.parse(antes);
  selecionada = selAntes;
  if (base !== undefined && pendente !== base) pendente = antes;
  vivasEmVoo.forEach(function (refazer) { refazer(efeito); });
  limparVivas();
  await restaurarPainel(minha, motivo, opcoes);
}

function guardarViva(i, mudanca) {
  if (vivasEmVoo) vivasEmVoo.push(function (obj) { if (obj.layers[i]) mudanca(obj.layers[i]); });
}

function fecharNaFila() {
  filaDeEdicoes = filaDeEdicoes.then(fecharEdicaoViva).catch(function () {});
}
