// Fila de edições (máquina MF): mudar() roda uma edição por vez, na ordem em que começaram; fecharNaFila encadeia o
// fechamento da viva na fila; guardarViva guarda as vivas que mudarAgora refaz se a edição em voo falhar.
// Carregado antes de app.js (script clássico: as variáveis `var` são globais, como em edicao_viva.js).
// Quem chama: app.js (editar, editarLeve), painel.js (guardarViva), edicao_viva.js (fecharNaFila, pelo timer) e
// historico.js (filaDeEdicoes, na vez do desfazer).
// Edições (mudar) rodam uma por vez, na ordem em que começaram: a falha de uma (que volta ao objeto de antes)
// não apaga a que já deu certo (M2), e um desfazer em voo só lê a pilha depois da entrada da edição (M2b).
var filaDeEdicoes = Promise.resolve();
// Vivas feitas enquanto uma edição está em voo (de mudarAgora até o resultado). Se ela falha e o objeto volta ao de
// antes, essas vivas são refeitas nele. null fora de uma edição em voo.
var vivasEmVoo = null;

// Muda o objeto e aplica; se a mudança lançar ou o runtime recusar, volta ao objeto de antes e mostra o motivo.
// `pilha`: a edição entra no histórico agora (as vivas entram por antesDaEdicaoViva).
function mudar(mudanca, completo, pilha) {
  if (efeitoDoPainel && efeito !== efeitoDoPainel) return Promise.resolve(); // abrir em voo: o painel ainda é do efeito de antes
  var doc = documento; // lido agora: um abrir que troque o efeito até a vez desta edição a torna obsoleta
  var vez = filaDeEdicoes.then(function () { return mudarAgora(mudanca, completo, pilha, doc); });
  filaDeEdicoes = vez.catch(function () {});
  return vez;
}

// Se `mudanca` lança, `base` fica undefined e `pendente` fica como ela deixou (não se grava `antes` nele): a viva que
// mudanca fechou (editar) já entrou na pilha, então pendente é null; a que mudanca abriu (editarLeve) guarda o estado de
// antes dela. Vivas não começam no meio de mudanca (é síncrona), então nenhuma começou em voo que precise ser ajustada.
async function mudarAgora(mudanca, completo, pilha, doc) {
  if (doc !== documento) return; // um abrir trocou o efeito depois que a edição entrou na fila
  var antes = JSON.stringify(efeito), selAntes = selecionada, motivo, base;
  vivasEmVoo = [];
  try {
    mudanca();
    base = pendente; // depois de mudanca(), que fecha a viva anterior: só uma viva que começa em voo muda `pendente` daqui em diante
    if (await aplicar(completo)) {
      if (pilha && doc === documento) empilharEstado(historico, antes); // a edição superada por um abrir não entra na pilha do documento novo
      vivasEmVoo = null;
      return;
    }
    motivo = barraDeErro.textContent;
  } catch (e) {
    motivo = e.message;
  }
  if (doc !== documento) { vivasEmVoo = null; return; } // um abrir trocou o efeito durante a edição; o restauro sobrescreveria o documento novo
  efeito = JSON.parse(antes);
  selecionada = selAntes; // a seleção que a edição mexeu volta junto com o objeto
  if (base !== undefined && pendente !== base) pendente = antes; // a viva que começou em voo tem o estado de A: o de antes de A entra no seu lugar
  vivasEmVoo.forEach(function (refazer) { refazer(efeito); });
  vivasEmVoo = null;
  var restaurou = await aplicar(true).catch(function () { return false; }); // se deu certo, aplicar já refez o painel
  if (!restaurou) remontarPainel(); // o painel de antes já não vale (mesmo se o restauro falhou): a guarda não pode travar as edições
  mostrar(motivo);
}

// Edição viva no objeto (camada i): `mudanca` é refeita no objeto que volta, se a edição em voo falhar (mudarAgora).
function guardarViva(i, mudanca) {
  if (vivasEmVoo) vivasEmVoo.push(function (obj) { if (obj.layers[i]) mudanca(obj.layers[i]); });
}

// A pausa fecha a viva na fila: com uma edição em voo, espera por ela (que pode falhar e refazer a viva).
// Um fechamento que lança não pode deixar a fila rejeitada (as edições seguintes seriam puladas): o erro não passa daqui.
function fecharNaFila() {
  filaDeEdicoes = filaDeEdicoes.then(fecharEdicaoViva).catch(function () {});
}
