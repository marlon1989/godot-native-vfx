// O efeito como objeto JS: texto canônico para o git (ordem de chaves fixa, 2 espaços), efeito novo e camadas padrão.
// type e start ficam antes de duration, que é o do efeito (raiz) e o do rastro (camada), depois de width.
var ORDEM_DAS_CHAVES = ["id", "type", "start", "end", "follow", "width", "duration", "velocity", "x", "y", "seed", "color_space", "layers", "sheet",
  "amplitude", "decay", "shader", "frames", "fps", "blend", "rotation", "intensity", "burst", "rate", "max_particles", "life", "speed",
  "angle", "gravity", "scale", "min", "max", "curve", "texture", "gradient", "color", "uniforms"];

function porOrdemDasChaves(a, b) {
  var i = ORDEM_DAS_CHAVES.indexOf(a), j = ORDEM_DAS_CHAVES.indexOf(b);
  i = i < 0 ? ORDEM_DAS_CHAVES.length : i; // desconhecidas (nomes de uniform) depois, em ordem alfabética
  j = j < 0 ? ORDEM_DAS_CHAVES.length : j;
  return i - j || (a < b ? -1 : a > b ? 1 : 0);
}

function ehObjeto(v) { return v !== null && typeof v === "object" && !Array.isArray(v); }

function paraTexto(v, nivel) {
  var recuo = "  ".repeat(nivel + 1), fim = "  ".repeat(nivel);
  if (Array.isArray(v) && !v.some(ehObjeto)) return JSON.stringify(v); // curva, gradiente, vec3: numa linha
  if (Array.isArray(v)) {
    return "[\n" + v.map(function (x) { return recuo + paraTexto(x, nivel + 1); }).join(",\n") + "\n" + fim + "]";
  }
  if (!ehObjeto(v) || !Object.keys(v).length) return JSON.stringify(v);
  var linhas = Object.keys(v).sort(porOrdemDasChaves).map(function (k) {
    return recuo + JSON.stringify(k) + ": " + paraTexto(v[k], nivel + 1);
  });
  return "{\n" + linhas.join(",\n") + "\n" + fim + "}";
}

function serializar(efeito) { return paraTexto(efeito, 0); }

// Texto de um arquivo no formato canônico, para comparar sem depender da formatação de quem escreveu.
function canonico(texto) { return serializar(JSON.parse(texto)); }

function novoEfeito(id) { return { id: id, duration: 60, seed: 1, layers: [] }; }

// Camada nova com valores aceitos pelo parser; `folha` e `shader` são os primeiros nomes disponíveis.
function camadaPadrao(tipo, folha, shader) {
  var padroes = {
    flipbook: { type: "flipbook", start: 0, sheet: folha, frames: 8, fps: 10, scale: 1, blend: "alpha" },
    flash: { type: "flash", start: 0, color: "#ffffff", intensity: 1, frames: 12 },
    particles: { type: "particles", start: 0, burst: 20, life: { min: 20, max: 40 }, speed: { min: 60, max: 180 } },
    particles3d: { type: "particles3d", start: 0, life: 30, amount: 8 },
    shader: { type: "shader", start: 0, shader: shader },
    trail: { type: "trail", start: 0, width: 8, duration: 40, velocity: { x: 180, y: -120 }, gravity: 240,
      gradient: [[0, "#ffffff"], [1, "#ffffff00"]] },
    screen: { type: "screen", start: 0, amplitude: 12, decay: 0.3 }, /* shake curto; sem shader até escolher um */
    trail3d: { type: "trail3d", start: 0, life: 60, length: 100 },
  };
  return padroes[tipo];
}

// Campo "end" do painel, pelo texto digitado: vazio (ou só espaços) tira a chave (a camada para só no fim do efeito).
// Sem outra regra: o número vai ao objeto e o parser C decide (inteiro em (start, 1e6]); ele marca o campo se recusar.
function fimDigitado(camada, texto) {
  var t = texto.trim();
  if (t === "") delete camada.end;
  else camada.end = Number(t);
}

function nomeDigitado(camada, texto) {
  var nome = texto.trim();
  if (nome) camada.name = nome;
  else delete camada.name;
}

function rotuloDaCamada(camada, i) { return i + " · " + (camada.name || camada.type); }

// Campo "follow", só nas camadas 3D (o parser recusa a chave nas outras). Ausente = ligado (padrão do parser).
function temSeguir(tipo) { return tipo === "particles3d" || tipo === "trail3d"; }

// Desmarcar grava follow: false; remarcar tira a chave, para o objeto voltar ao texto de antes.
function definirSeguir(camada, ligado) {
  if (ligado) delete camada.follow;
  else camada.follow = false;
}

// Não salvo: o efeito aberto difere do último texto salvo ou carregado (comparação no texto canônico).
function naoSalvoEm(efeito, salvo) { return efeito !== null && serializar(efeito) !== salvo; }

// Pilha de desfazer/refazer: textos JSON do efeito (cópias), o mais recente no fim de cada lista.
var LIMITE_HISTORICO = 100;
var PILHA_OPOSTA = { desfazer: "refazer", refazer: "desfazer" };

function novoHistorico(aoEmpilhar) {
  var h = { desfazer: [], refazer: [] };
  if (aoEmpilhar) h.aoEmpilhar = aoEmpilhar;
  return h;
}

// Uma edição nova entra na pilha e apaga o que se podia refazer.
function empilharEstado(h, texto) {
  h.desfazer.push(texto);
  if (h.desfazer.length > LIMITE_HISTORICO) h.desfazer.shift();
  h.refazer = [];
  if (h.aoEmpilhar) h.aoEmpilhar();
}

// Texto do topo da pilha `lado` (sem tirar da pilha), ou null se ela está vazia.
function proximoEstado(h, lado) {
  var p = h[lado];
  return p.length ? p[p.length - 1] : null;
}

// Tira o topo de `lado` e guarda `atual` na pilha oposta; devolve o texto tirado.
function andarEstado(h, lado, atual) {
  h[PILHA_OPOSTA[lado]].push(atual);
  return h[lado].pop();
}

// Campo que a mensagem do runtime cita: {camada, campo} (camada null para campos da raiz), ou null.
function campoDoErro(msg) {
  var m = /layers\[(\d+)\]\.([\w.]+)/.exec(msg) || /set_(?:param|uniform)\((\d+), "([^"]+)"\)/.exec(msg);
  if (m) return { camada: +m[1], campo: m[2] };
  m = /campo "(\w+)" ausente/.exec(msg);
  return m ? { camada: null, campo: m[1] } : null;
}

function formatarErroUI(msg) {
  return msg.replace(/\b(?:linha \d+|set_(?:param|uniform)\([^)]+\)):\s*/g, "");
}

// Campo de texto (ou número): ali, Ctrl+Z é do campo e espaço e setas são letras e cursor.
function digitando(alvo) {
  if (alvo.tag === "TEXTAREA") return true;
  return alvo.tag === "INPUT" && ["", "text", "number", "search", "email", "url", "tel", "password"].indexOf(alvo.tipo) >= 0;
}

// Controles que usam espaço e setas por conta própria (campo, seletor, botão, slider, caixa).
function controle(alvo) { return ["INPUT", "SELECT", "TEXTAREA", "BUTTON"].indexOf(alvo.tag) >= 0; }

// Ctrl+Z e Ctrl+Shift+Z: desfazer e refazer, salvo quando se digita num campo de texto.
function acaoDeCtrl(k, shift, alvo) {
  if (k !== "z" || digitando(alvo)) return null;
  return shift ? "refazer" : "desfazer";
}

// Ação de uma tecla do editor, ou null. `ev` tem key, ctrlKey, metaKey e shiftKey; `alvo` é {tag, tipo} do
// elemento com o foco. Ctrl+S salva em qualquer foco (Ctrl+Shift+S não).
function acaoDoTeclado(ev, alvo) {
  var k = ev.key.toLowerCase(), ctrl = ev.ctrlKey || ev.metaKey;
  if (ctrl && k === "s" && !ev.shiftKey) return "salvar";
  if (ctrl) return acaoDeCtrl(k, ev.shiftKey, alvo);
  if (controle(alvo)) return null;
  if (ev.key === " ") return "alternar";
  if (ev.key === "ArrowLeft") return "passo-1";
  if (ev.key === "ArrowRight") return "passo+1";
  return null;
}

// Um item por parâmetro do esquema: um par [min, max] quando `x.min` vem seguido de `x.max`; senão o próprio item.
function agruparFaixas(esquema) {
  var itens = [];
  for (var k = 0; k < esquema.length; k++) {
    var a = esquema[k], b = esquema[k + 1];
    if (b && a.path === b.path.replace(/\.max$/, ".min")) {
      itens.push([a, b]);
      k++;
    } else {
      itens.push(a);
    }
  }
  return itens;
}

if (typeof module !== "undefined") {
  module.exports = {
    serializar: serializar, canonico: canonico, novoEfeito: novoEfeito, camadaPadrao: camadaPadrao,
    naoSalvoEm: naoSalvoEm, novoHistorico: novoHistorico, empilharEstado: empilharEstado,
    proximoEstado: proximoEstado, andarEstado: andarEstado, campoDoErro: campoDoErro,
    acaoDoTeclado: acaoDoTeclado, agruparFaixas: agruparFaixas,
    fimDigitado: fimDigitado, nomeDigitado: nomeDigitado, temSeguir: temSeguir, definirSeguir: definirSeguir,
  };
}
