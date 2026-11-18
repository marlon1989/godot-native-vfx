// Histórico de desfazer e refazer (máquina MH): a pilha `historico`, a trava `ocupadoHistorico`, limparHistorico,
// andarHistorico e andarAgora. Carregado antes de app.js (script clássico: as variáveis `var` são globais, como em
// edicao_viva.js). Quem chama: app.js (abrir, novo, importarGodot e as teclas). andarAgora usa irPara (app.js) e
// os fechamentos de edicao_viva.js; limparHistorico descarta a edição viva.

var historico = novoHistorico(atualizarBotoesHistorico), ocupadoHistorico = false;

function atualizarBotoesHistorico() {
  var viva = pendente !== null && documentoDaViva === documento && pendente !== JSON.stringify(efeito);
  document.getElementById("desfazer").disabled = !viva && historico.desfazer.length === 0;
  document.getElementById("refazer").disabled = viva || historico.refazer.length === 0;
}

// Efeito novo ou carregado: a pilha começa vazia.
function limparHistorico() {
  descartarEdicaoViva();
  historico = novoHistorico(atualizarBotoesHistorico);
  atualizarBotoesHistorico();
}

// Desfazer e refazer: o topo da pilha vira o efeito e só então sai dela (o atual vai para a outra pilha).
// Uma por vez: enquanto uma aplica, a tecla seguinte é ignorada. Entra na fila de edições: nenhuma edição aplica no meio (M2b).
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

// Na vez do desfazer na fila: uma edição em voo (pilha=true) já pôs a sua entrada na pilha antes de a pilha ser lida.
async function andarAgora(lado) {
  var abrindo = emAbertura && emAbertura.minha === geracao ? emAbertura : null; // o desfazer supera este abrir: o "atual" é o de antes dele
  if (abrindo) fecharEdicaoVivaDoDocumento(abrindo.documento, abrindo.efeito);
  else fecharEdicaoViva();
  var texto = proximoEstado(historico, lado), atual = JSON.stringify(abrindo ? abrindo.efeito : efeito);
  if (texto === null) return;
  await irPara(texto);
  // pelo estado final, não pelo retorno: superado, quem o superou pode ter deixado o efeito desfeito (ou outro);
  // e só se o texto ainda está no topo (um abrir que deu certo no meio troca a pilha)
  var desfeito = JSON.stringify(efeito) === JSON.stringify(JSON.parse(texto));
  if (desfeito && proximoEstado(historico, lado) === texto) {
    andarEstado(historico, lado, atual);
    atualizarBotoesHistorico();
  }
}
