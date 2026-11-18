// Caracterização da máquina MV (edição viva: pendente, fechamento, antesDaEdicaoViva, fecharEdicaoViva) em edicao_viva.js.
// Testes diretos nas funções, sem fetch: passam no HEAD e não mudam na extração (G0b, C2).
const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const RAIZ = path.join(__dirname, "..");
const PAUSA_VIVA = 400; // PAUSA_DA_EDICAO_VIVA de edicao_viva.js
const efeitoJson = (seed = 1) => JSON.stringify({ id: "a", duration: 60, seed, layers: [{ type: "flash", start: 0, frames: 2 }] });

function harness(texto) {
  const h = { chamadas: [] }, elementos = {};
  const el = () => ({ style: {}, options: [], hidden: false, value: "", textContent: "", append(o) { this.options.push(o); } });
  h.ctx = {
    setTimeout, clearTimeout, requestAnimationFrame: (cb) => cb(),
    fetch: () => new Promise(() => {}),
    document: { getElementById: (id) => (elementos[id] ||= el()), querySelectorAll: () => [], addEventListener() {} },
    window: {}, EventSource: class {},
    Option: class { constructor(t, v) { this.textContent = t; this.value = v; } },
    Module: { ccall: (nome, _tipo, _tipos, args) => { h.chamadas.push({ nome, args }); return nome === "vfx_last_error" ? "" : 0; } },
  };
  vm.createContext(h.ctx);
  for (const f of ["efeito.js", "timeline.js", "carga_shaders.js", "edicao_viva.js", "historico.js", "fila.js", "abertura.js", "app.js", "app_entrada.js", "painel.js", "painel_uniforms.js"]) {
    vm.runInContext(fs.readFileSync(path.join(RAIZ, "web", f), "utf8"), h.ctx, { filename: f });
  }
  h.ctx.montarPainel = () => {};
  h.ctx.marcarCampo = () => {};
  h.ctx.montarTimeline = () => {};
  h.ctx.abrirSecoes = () => {};
  h.ctx.rolarAte = () => {};
  h.ctx.efeito = JSON.parse(texto);
  h.ctx.efeitoDoPainel = h.ctx.efeito;
  h.ctx.salvo = "";
  h.ctx.ARQUIVO = "a.json";
  return h;
}

const esperarPausa = () => new Promise((r) => setTimeout(r, PAUSA_VIVA + 50));

test("MV: descartarEdicaoViva zera o timer, a pendência e o documento", () => {
  const { ctx } = harness(efeitoJson());
  ctx.antesDaEdicaoViva(); ctx.descartarEdicaoViva();
  assert.deepEqual([ctx.fechamento, ctx.pendente, ctx.documentoDaViva], [null, null, null]);
});

// Vivas seguidas dentro da pausa: o estado guardado é o da primeira; a pausa só conta a partir da última.
test("MV: duas vivas dentro da pausa viram uma entrada, com o estado de antes da primeira", async () => {
  const h = harness(efeitoJson(1));
  h.ctx.antesDaEdicaoViva();
  h.ctx.efeito.seed = 2;
  h.ctx.antesDaEdicaoViva();
  h.ctx.efeito.seed = 3;
  await esperarPausa();
  assert.equal(h.ctx.historico.desfazer.length, 1, "uma entrada só");
  assert.equal(JSON.parse(h.ctx.historico.desfazer.at(-1)).seed, 1, "a entrada tem a seed de antes da primeira viva");
  assert.equal(h.ctx.pendente, null, "a viva fechou");
});

// fecharEdicaoViva compara a pendência com o que o painel mostra: igual não entra na pilha; diferente entra.
test("MV: fecharEdicaoViva sem mudança em relação ao painel não empilha; com mudança empilha o estado de antes", () => {
  const h = harness(efeitoJson(1));
  h.ctx.antesDaEdicaoViva();
  h.ctx.fecharEdicaoViva();
  assert.equal(h.ctx.historico.desfazer.length, 0, "sem mudança, nada na pilha");
  assert.equal(h.ctx.pendente, null);
  h.ctx.antesDaEdicaoViva();
  h.ctx.efeito.seed = 2;
  h.ctx.fecharEdicaoViva();
  assert.equal(h.ctx.historico.desfazer.length, 1, "com mudança, uma entrada");
  assert.equal(JSON.parse(h.ctx.historico.desfazer.at(-1)).seed, 1);
});

// limparHistorico (efeito novo ou carregado) descarta a viva pendente e cancela o fechamento agendado:
// uma viva nova começada logo depois não pode ser fechada pelo timer da antiga.
test("MV: limparHistorico zera a pendência; uma viva nova depois dela fecha só na sua própria pausa", async () => {
  const h = harness(efeitoJson(1));
  h.ctx.antesDaEdicaoViva();
  h.ctx.efeito.seed = 2;
  h.ctx.limparHistorico();
  assert.equal(h.ctx.pendente, null, "pendência zerada");
  await new Promise((r) => setTimeout(r, 200));
  h.ctx.antesDaEdicaoViva();                       // viva nova, 200 ms depois da limpeza
  h.ctx.efeito.seed = 5;
  await new Promise((r) => setTimeout(r, PAUSA_VIVA - 100)); // 400 ms desde a antiga: o timer antigo já teria disparado
  assert.equal(h.ctx.historico.desfazer.length, 0, "a viva nova ainda não fechou");
  assert.notEqual(h.ctx.pendente, null, "a viva nova segue pendente");
  await esperarPausa();                            // a pausa da viva nova passa
  assert.equal(h.ctx.historico.desfazer.length, 1, "a viva nova fecha na sua pausa");
  assert.equal(JSON.parse(h.ctx.historico.desfazer.at(-1)).seed, 2, "com o estado de antes dela (seed 2, antes de 5)");
});
