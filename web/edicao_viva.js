var pendente = null, fechamento = null;
var documentoDaViva;
var PAUSA_DA_EDICAO_VIVA = 400;

function antesDaEdicaoViva() {
  if (pendente === null || documentoDaViva !== documento) {
    pendente = JSON.stringify(efeito);
    documentoDaViva = documento;
  }
  clearTimeout(fechamento);
  fechamento = setTimeout(fecharNaFila, PAUSA_DA_EDICAO_VIVA);
}

function fecharEdicaoViva() {
  fecharEdicaoVivaDoDocumento(documento, efeitoDoPainel || efeito);
}

function descartarEdicaoViva() {
  clearTimeout(fechamento);
  fechamento = null;
  pendente = null;
  documentoDaViva = null;
}

function fecharEdicaoVivaDoDocumento(doc, atual) {
  clearTimeout(fechamento);
  fechamento = null;
  if (pendente !== null && documentoDaViva === doc && pendente !== JSON.stringify(atual)) {
    empilharEstado(historico, pendente);
  }
  pendente = null;
  documentoDaViva = null;
}
