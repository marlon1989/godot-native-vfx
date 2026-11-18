// Fase 5 (etapa A): pilha de desfazer, não salvo, erro apontando o campo, atalhos, conversão pixel->quadro,
// régua, seleção de camada e agrupamento dos min/max do esquema. Funções puras: nada de DOM aqui.
const test = require("node:test");
const assert = require("node:assert/strict");
const {
  serializar, canonico, novoEfeito, naoSalvoEm, novoHistorico, empilharEstado, proximoEstado, andarEstado,
  campoDoErro, acaoDoTeclado, agruparFaixas, nomeDigitado,
} = require("../web/efeito.js");
const {
  quadroEm, inicioArrastado, passoDaRegua, selecaoAposRemover, selecaoAposDeslocar, selecaoValida,
} = require("../web/timeline.js");

test("pilha de desfazer e refazer: ida e volta pelos estados, espiar não tira da pilha", () => {
  const h = novoHistorico();
  empilharEstado(h, "a");
  empilharEstado(h, "b");
  assert.equal(proximoEstado(h, "desfazer"), "b");
  assert.equal(proximoEstado(h, "desfazer"), "b", "espiar não consome");
  assert.equal(andarEstado(h, "desfazer", "c"), "b");
  assert.equal(andarEstado(h, "desfazer", "b"), "a");
  assert.equal(proximoEstado(h, "desfazer"), null, "nada antes de 'a'");
  assert.equal(proximoEstado(h, "refazer"), "b");
  assert.equal(andarEstado(h, "refazer", "a"), "b");
  assert.equal(andarEstado(h, "refazer", "b"), "c");
  assert.equal(proximoEstado(h, "refazer"), null, "nada depois de 'c'");
});

test("pilha: uma edição nova apaga o refazer; o limite guarda as últimas 100", () => {
  const h = novoHistorico();
  empilharEstado(h, "a");
  andarEstado(h, "desfazer", "b");
  empilharEstado(h, "z");
  assert.equal(proximoEstado(h, "refazer"), null);
  for (let k = 0; k < 150; k++) empilharEstado(h, String(k));
  assert.equal(h.desfazer.length, 100);
  assert.equal(proximoEstado(h, "desfazer"), "149");
});

test("não salvo: compara o efeito com o último texto salvo, sem depender da formatação", () => {
  const e = novoEfeito("t");
  assert.equal(naoSalvoEm(e, ""), true, "efeito novo ainda não foi salvo");
  const salvo = serializar(e);
  assert.equal(naoSalvoEm(e, salvo), false);
  assert.equal(naoSalvoEm(e, canonico(JSON.stringify(e))), false, "formatação de quem escreveu não conta");
  e.duration = 61;
  assert.equal(naoSalvoEm(e, salvo), true);
  e.duration = 60;
  assert.equal(naoSalvoEm(e, salvo), false, "voltar ao salvo apaga a marca");
  assert.equal(naoSalvoEm(null, ""), false, "sem efeito aberto");
});

test("erro do runtime: aponta o campo e a camada que a mensagem cita", () => {
  assert.deepEqual(campoDoErro('linha 5: campo "layers[2].life.min" ausente ou inválido'), { camada: 2, campo: "life.min" });
  assert.deepEqual(campoDoErro('linha 4: layers[0].color "#xyz" inválida'), { camada: 0, campo: "color" });
  assert.deepEqual(campoDoErro('set_param(0, "life.min"): valor fora de faixa'), { camada: 0, campo: "life.min" });
  assert.deepEqual(campoDoErro('set_uniform(3, "u_k"): valor fora de faixa'), { camada: 3, campo: "u_k" });
  assert.deepEqual(campoDoErro('linha 1: campo "duration" ausente ou inválido'), { camada: null, campo: "duration" });
  assert.equal(campoDoErro("linha 1: JSON inválido"), null, "sem campo citado");
  assert.equal(campoDoErro(""), null);
});

// Alvos com o foco, como {tag, tipo} do elemento.
const CORPO = { tag: "BODY", tipo: "" };
const campoDe = (tag, tipo = "") => ({ tag, tipo });
const tecla = (key, extra = {}) => Object.assign({ key, ctrlKey: false, metaKey: false, shiftKey: false }, extra);

test("Lote 2: nome opcional é aparado e volta ao JSON original quando apagado", () => {
  const efeito = novoEfeito("t");
  const camada = { type: "flash", start: 0, color: "#ffffff" };
  efeito.layers.push(camada);
  const original = serializar(efeito);
  nomeDigitado(camada, "  Impacto  ");
  assert.equal(camada.name, "Impacto");
  assert.match(serializar(efeito), /"color": "#ffffff",\n\s+"name": "Impacto"/);
  nomeDigitado(camada, "   ");
  assert.equal(Object.hasOwn(camada, "name"), false);
  assert.equal(serializar(efeito), original);
});

test("atalhos sem Ctrl: espaço e setas valem no corpo e ficam com o controle que tem o foco", () => {
  assert.equal(acaoDoTeclado(tecla(" "), CORPO), "alternar");
  assert.equal(acaoDoTeclado(tecla("ArrowLeft"), CORPO), "passo-1");
  assert.equal(acaoDoTeclado(tecla("ArrowRight"), CORPO), "passo+1");
  assert.equal(acaoDoTeclado(tecla(" "), campoDe("INPUT", "range")), null, "slider usa setas e espaço");
  assert.equal(acaoDoTeclado(tecla("ArrowLeft"), campoDe("INPUT", "range")), null);
  assert.equal(acaoDoTeclado(tecla(" "), campoDe("INPUT", "text")), null, "texto recebe espaço");
  assert.equal(acaoDoTeclado(tecla(" "), campoDe("SELECT")), null);
  assert.equal(acaoDoTeclado(tecla(" "), campoDe("BUTTON")), null, "espaço no botão já é o clique dele");
  assert.equal(acaoDoTeclado(tecla("ArrowRight"), campoDe("INPUT", "checkbox")), null);
  assert.equal(acaoDoTeclado(tecla("z"), CORPO), null, "z sem Ctrl não faz nada");
});

test("Ctrl+Z e Ctrl+Shift+Z valem fora de campo de texto (slider, cor, seletor, corpo)", () => {
  for (const alvo of [CORPO, campoDe("INPUT", "range"), campoDe("INPUT", "color"), campoDe("SELECT")]) {
    assert.equal(acaoDoTeclado(tecla("z", { ctrlKey: true }), alvo), "desfazer", alvo.tag + " " + alvo.tipo);
    assert.equal(acaoDoTeclado(tecla("Z", { ctrlKey: true, shiftKey: true }), alvo), "refazer", alvo.tag + " " + alvo.tipo);
  }
  assert.equal(acaoDoTeclado(tecla("z", { metaKey: true }), CORPO), "desfazer", "Cmd no Mac");
});

test("Ctrl+Z num campo de texto ou número é do campo (desfazer de texto)", () => {
  for (const alvo of [campoDe("INPUT", "number"), campoDe("INPUT", "text"), campoDe("TEXTAREA")]) {
    assert.equal(acaoDoTeclado(tecla("z", { ctrlKey: true }), alvo), null, alvo.tag + " " + alvo.tipo);
    assert.equal(acaoDoTeclado(tecla("Z", { ctrlKey: true, shiftKey: true }), alvo), null, alvo.tag + " " + alvo.tipo);
  }
});

test("Ctrl+S salva em qualquer foco, inclusive em campo; Ctrl+Shift+S não salva", () => {
  for (const alvo of [CORPO, campoDe("INPUT", "number"), campoDe("INPUT", "range"), campoDe("SELECT")]) {
    assert.equal(acaoDoTeclado(tecla("s", { ctrlKey: true }), alvo), "salvar", alvo.tag + " " + alvo.tipo);
  }
  assert.equal(acaoDoTeclado(tecla("S", { ctrlKey: true, shiftKey: true }), CORPO), null);
  assert.equal(acaoDoTeclado(tecla("s"), CORPO), null, "s sem Ctrl");
});

test("pixel -> quadro: régua e arrasto, sempre inteiros em [0, total]", () => {
  assert.equal(quadroEm(0, 200, 60), 0);
  assert.equal(quadroEm(50, 200, 60), 15);
  assert.equal(quadroEm(53, 200, 60), 16, "15,9 arredonda");
  assert.equal(quadroEm(200, 200, 60), 60);
  assert.equal(quadroEm(999, 200, 60), 60, "passou da régua");
  assert.equal(quadroEm(-5, 200, 60), 0, "antes da régua");
  assert.equal(quadroEm(999, 200, 60.5), 60, "total não inteiro: o último frame é inteiro");
  assert.equal(inicioArrastado(10, 50, 200, 60), 25, "10 + 15");
  assert.equal(inicioArrastado(0, 6, 200, 60), 2, "1,8 arredonda");
  assert.equal(inicioArrastado(10, -100, 200, 60), 0, "não passa de zero");
  assert.equal(inicioArrastado(58, 100, 200, 60), 60, "não passa do total");
});

test("régua: marca a cada 6 ou 12 quadros, conforme o total, e nunca mais de 20 marcas", () => {
  assert.equal(passoDaRegua(60), 6);
  assert.equal(passoDaRegua(200), 12);
  assert.equal(passoDaRegua(600), 60);
  for (const total of [30, 90, 150, 240, 500, 1000, 5000]) {
    assert.ok(total / passoDaRegua(total) <= 20, "marcas demais em " + total);
  }
});

test("seleção de camada: remover e deslocar acompanham a camada selecionada", () => {
  assert.equal(selecaoAposRemover(2, 0), 1, "a selecionada desce uma posição");
  assert.equal(selecaoAposRemover(2, 2), -1, "removeu a selecionada");
  assert.equal(selecaoAposRemover(2, 3), 2, "remoção depois dela não muda nada");
  assert.equal(selecaoAposRemover(-1, 0), -1, "nenhuma selecionada");
  assert.equal(selecaoAposDeslocar(1, 1, -1), 0, "a selecionada subiu");
  assert.equal(selecaoAposDeslocar(0, 1, -1), 1, "a que subiu por cima dela desce");
  assert.equal(selecaoAposDeslocar(2, 1, -1), 2, "não envolvida");
});

test("seleção válida: fora da faixa de camadas vira nenhuma (ex.: desfazer um adicionar)", () => {
  assert.equal(selecaoValida(2, 3), 2);
  assert.equal(selecaoValida(3, 3), -1, "a última selecionada já não existe");
  assert.equal(selecaoValida(0, 0), -1, "efeito sem camadas");
  assert.equal(selecaoValida(-1, 2), -1);
});

test("min e max do mesmo parâmetro viram uma faixa; o resto fica sozinho", () => {
  const esquema = [{ path: "life.min" }, { path: "life.max" }, { path: "rate" }, { path: "speed.min" }, { path: "scale.max" }];
  assert.deepEqual(agruparFaixas(esquema), [[esquema[0], esquema[1]], esquema[2], esquema[3], esquema[4]]);
  assert.deepEqual(agruparFaixas([{ path: "rate" }]), [{ path: "rate" }]);
});
