var ORDEM_DAS_CHAVES = ["id", "type", "start", "end", "follow", "width", "duration", "velocity", "x", "y", "seed", "color_space", "layers", "sheet",
  "amplitude", "decay", "shader", "frames", "fps", "blend", "rotation", "intensity", "burst", "rate", "max_particles", "life", "speed",
  "angle", "gravity", "scale", "min", "max", "curve", "texture", "gradient", "color", "uniforms"];

function porOrdemDasChaves(a, b) {
  var i = ORDEM_DAS_CHAVES.indexOf(a), j = ORDEM_DAS_CHAVES.indexOf(b);
  i = i < 0 ? ORDEM_DAS_CHAVES.length : i;
  j = j < 0 ? ORDEM_DAS_CHAVES.length : j;
  return i - j || (a < b ? -1 : a > b ? 1 : 0);
}

function ehObjeto(v) { return v !== null && typeof v === "object" && !Array.isArray(v); }

function paraTexto(v, nivel) {
  var recuo = "  ".repeat(nivel + 1), fim = "  ".repeat(nivel);
  if (Array.isArray(v) && !v.some(ehObjeto)) return JSON.stringify(v);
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

function canonico(texto) { return serializar(JSON.parse(texto)); }

function novoEfeito(id) { return { id: id, duration: 60, seed: 1, layers: [] }; }

function camadaPadrao(tipo, folha, shader) {
  var padroes = {
    flipbook: { type: "flipbook", start: 0, sheet: folha, frames: 8, fps: 10, scale: 1, blend: "alpha" },
    flash: { type: "flash", start: 0, color: "#ffffff", intensity: 1, frames: 12 },
    particles: { type: "particles", start: 0, burst: 20, life: { min: 20, max: 40 }, speed: { min: 60, max: 180 } },
    particles3d: { type: "particles3d", start: 0, life: 30, amount: 8 },
    shader: { type: "shader", start: 0, shader: shader },
    trail: { type: "trail", start: 0, width: 8, duration: 40, velocity: { x: 180, y: -120 }, gravity: 240,
      gradient: [[0, "#ffffff"], [1, "#ffffff00"]] },
    screen: { type: "screen", start: 0, amplitude: 12, decay: 0.3 },
    trail3d: { type: "trail3d", start: 0, life: 60, length: 100 },
  };
  return padroes[tipo];
}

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

function temSeguir(tipo) { return tipo === "particles3d" || tipo === "trail3d"; }

function definirSeguir(camada, ligado) {
  if (ligado) delete camada.follow;
  else camada.follow = false;
}

function naoSalvoEm(efeito, salvo) { return efeito !== null && serializar(efeito) !== salvo; }

var LIMITE_HISTORICO = 100;
var PILHA_OPOSTA = { desfazer: "refazer", refazer: "desfazer" };

function novoHistorico(aoEmpilhar) {
  var h = { desfazer: [], refazer: [] };
  if (aoEmpilhar) h.aoEmpilhar = aoEmpilhar;
  return h;
}

function empilharEstado(h, texto) {
  h.desfazer.push(texto);
  if (h.desfazer.length > LIMITE_HISTORICO) h.desfazer.shift();
  h.refazer = [];
  if (h.aoEmpilhar) h.aoEmpilhar();
}

function proximoEstado(h, lado) {
  var p = h[lado];
  return p.length ? p[p.length - 1] : null;
}

function andarEstado(h, lado, atual) {
  h[PILHA_OPOSTA[lado]].push(atual);
  return h[lado].pop();
}

function campoDoErro(msg) {
  var m = /layers\[(\d+)\]\.([\w.]+)/.exec(msg) || /set_(?:param|uniform)\((\d+), "([^"]+)"\)/.exec(msg);
  if (m) return { camada: +m[1], campo: m[2] };
  m = /campo "(\w+)" ausente/.exec(msg);
  return m ? { camada: null, campo: m[1] } : null;
}

function formatarErroUI(msg) {
  return msg.replace(/\b(?:linha \d+|set_(?:param|uniform)\([^)]+\)):\s*/g, "");
}

function digitando(alvo) {
  if (alvo.tag === "TEXTAREA") return true;
  return alvo.tag === "INPUT" && ["", "text", "number", "search", "email", "url", "tel", "password"].indexOf(alvo.tipo) >= 0;
}

function controle(alvo) { return ["INPUT", "SELECT", "TEXTAREA", "BUTTON"].indexOf(alvo.tag) >= 0; }

function acaoDeCtrl(k, shift, alvo) {
  if (k !== "z" || digitando(alvo)) return null;
  return shift ? "refazer" : "desfazer";
}

function acaoDoTeclado(ev, alvo) {
  var k = ev.key.toLowerCase(), ctrl = ev.ctrlKey || ev.metaKey;
  if (ev.altKey) return null;
  if (ctrl && k === "s" && !ev.shiftKey) return "salvar";
  if (ctrl) return acaoDeCtrl(k, ev.shiftKey, alvo);
  if (controle(alvo)) return null;
  if (k === "c") return "alternarCamera";
  if (k === "r") return "resetarCamera";
  if (k === "f") return "focarOrigem";
  if (ev.key === " ") return "alternar";
  if (ev.key === "ArrowLeft") return "passo-1";
  if (ev.key === "ArrowRight") return "passo+1";
  return null;
}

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
