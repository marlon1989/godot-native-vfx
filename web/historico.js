var historico = novoHistorico(atualizarBotoesHistorico), ocupadoHistorico = false;

function atualizarBotoesHistorico() {
  var viva = pendente !== null && documentoDaViva === documento && pendente !== JSON.stringify(efeito);
  document.getElementById("desfazer").disabled = !viva && historico.desfazer.length === 0;
  document.getElementById("refazer").disabled = viva || historico.refazer.length === 0;
}

function limparHistorico() {
  descartarEdicaoViva();
  historico = novoHistorico(atualizarBotoesHistorico);
  atualizarBotoesHistorico();
}

async function andarHistorico(lado) {
  if (ocupadoHistorico) return;
  ocupadoHistorico = true;
  try {
    var vez = filaDeEdicoes.then(function () { return andarAgora(lado); });
    filaDeEdicoes = vez.catch(function () {});
    await vez;
  } finally {
    ocupadoHistorico = false;
  }
}

async function andarAgora(lado) {
  var abrindo = emAbertura && emAbertura.minha === geracao ? emAbertura : null;
  if (abrindo) fecharEdicaoVivaDoDocumento(abrindo.documento, abrindo.efeito);
  else fecharEdicaoViva();
  var texto = proximoEstado(historico, lado), atual = JSON.stringify(abrindo ? abrindo.efeito : efeito);
  if (texto === null) return;
  await irPara(texto);
  var desfeito = JSON.stringify(efeito) === JSON.stringify(JSON.parse(texto));
  if (desfeito && proximoEstado(historico, lado) === texto) {
    andarEstado(historico, lado, atual);
    atualizarBotoesHistorico();
  }
}
