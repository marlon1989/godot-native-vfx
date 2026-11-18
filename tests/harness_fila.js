// Harness compartilhado de test_fila_painel.js e test_fila_correcoes.js (lote R1): contexto vm como em test_low_c.js,
// com os módulos de web/ na ordem do shell.html. O fetch dos shaders fica na fila `h.fila` e é respondido por drenar().
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const RAIZ = path.join(__dirname, "..");
const esperar = () => new Promise((r) => setImmediate(r));
const resposta = (texto, ok = true) => ({ ok, status: ok ? 200 : 404, text: async () => texto });
const efeitoJson = (layers = []) => JSON.stringify({ id: "a", duration: 60, seed: 1, layers });
const SHADER = { type: "shader", start: 0, shader: "onda" };
const FLASH = { type: "flash", start: 0, frames: 2 };
const PAUSA_VIVA = 400; // PAUSA_DA_EDICAO_VIVA de edicao_viva.js
const ultimoCarregado = (h) => JSON.parse(h.chamadas.filter((c) => c.nome === "vfx_load_json").at(-1).args[0]);

function harness(texto) {
  const h = { fila: [], chamadas: [] }, elementos = {};
  const el = () => ({ style: {}, options: [], hidden: false, value: "", textContent: "", append(o) { this.options.push(o); } });
  h.ctx = {
    setTimeout, clearTimeout, requestAnimationFrame: (cb) => cb(),
    fetch: (url) => new Promise((ok) => h.fila.push({ url, ok })),
    document: {
      getElementById: (id) => (elementos[id] ||= el()),
      createElement: () => ({ dataset: {}, filhos: [], append(...nos) { this.filhos.push(...nos); } }),
      querySelectorAll: () => [], addEventListener() {},
    },
    window: {}, EventSource: class {},
    Option: class { constructor(t, v) { this.textContent = t; this.value = v; } },
    Module: { ccall: (nome, _tipo, _tipos, args) => { h.chamadas.push({ nome, args }); return nome === "vfx_last_error" ? "" : 0; } },
  };
  vm.createContext(h.ctx);
  for (const f of ["efeito.js", "timeline.js", "carga_shaders.js", "edicao_viva.js", "historico.js", "fila.js", "abertura.js", "app.js", "app_entrada.js", "painel.js", "painel_uniforms.js"]) {
    vm.runInContext(fs.readFileSync(path.join(RAIZ, "web", f), "utf8"), h.ctx, { filename: f });
  }
  // o painel é carregado (ajustar e enviarUniform), mas não desenha: as seções não entram aqui
  for (const nome of ["montarPainel", "marcarCampo", "montarTimeline", "abrirSecoes", "rolarAte"]) h.ctx[nome] = () => {};
  h.ctx.efeito = JSON.parse(texto);
  h.ctx.efeitoDoPainel = h.ctx.efeito; // o painel foi montado para o efeito inicial (aplicar(true) faz isso)
  h.ctx.salvo = "";
  h.ctx.ARQUIVO = "a.json";
  return h;
}

// Espera a fila de edições andar até o fim, respondendo cada fetch de shader com um fonte qualquer.
async function drenar(h) {
  for (let i = 0; i < 20; i++) {
    await esperar();
    h.fila.splice(0).forEach((p) => p.ok(resposta("fonte")));
  }
  await h.ctx.filaDeEdicoes;
}

module.exports = { esperar, resposta, efeitoJson, SHADER, FLASH, PAUSA_VIVA, ultimoCarregado, harness, drenar };
