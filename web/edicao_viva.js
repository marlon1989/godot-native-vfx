// Edição viva (máquina MV): a pendência e o fechamento agendado. Carregado antes de app.js (script clássico:
// as variáveis `var` são globais, como em carga_shaders.js). Quem chama: app.js (editarLeve, editar), fila.js
// (mudarAgora, fecharNaFila), historico.js (limparHistorico, andarAgora) e painel.js (antesDaEdicaoViva).
var pendente = null, fechamento = null; // estado de antes da viva em curso (null fora dela) e o timer que a fecha
var documentoDaViva; // documento ao qual pertence a pendência
var PAUSA_DA_EDICAO_VIVA = 400; // ms sem mexer para a edição viva virar uma entrada da pilha

// Edição viva (arrastar um slider, mexer numa cor): guarda o estado de antes da primeira mudança. A pausa de
// PAUSA_DA_EDICAO_VIVA ms depois da última fecha a edição, que então vira uma entrada da pilha.
function antesDaEdicaoViva() {
  if (pendente === null || documentoDaViva !== documento) {
    pendente = JSON.stringify(efeito);
    documentoDaViva = documento;
  }
  clearTimeout(fechamento);
  fechamento = setTimeout(fecharNaFila, PAUSA_DA_EDICAO_VIVA);
}

function fecharEdicaoViva() {
  clearTimeout(fechamento);
  fechamento = null;
  // O .then de fecharNaFila passa um argumento. Só o Desfazer direto pode fechar a viva do painel de antes.
  var desfazendo = arguments.length === 0 && ocupadoHistorico && emAbertura &&
    emAbertura.minha === geracao && emAbertura.efeito === efeitoDoPainel;
  var doc = desfazendo ? emAbertura.documento : documento;
  if (pendente !== null && documentoDaViva === doc && pendente !== JSON.stringify(efeitoDoPainel || efeito)) {
    empilharEstado(historico, pendente);
  }
  pendente = null;
}
