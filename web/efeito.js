// O efeito como objeto JS: texto canônico para o git (ordem de chaves fixa, 2 espaços), efeito novo e camadas padrão.
var ORDEM_DAS_CHAVES = ["id", "duration", "seed", "layers", "type", "start", "sheet", "shader", "frames", "fps",
  "blend", "rotation", "intensity", "burst", "rate", "max_particles", "life", "speed", "angle", "gravity",
  "scale", "min", "max", "curve", "gradient", "color", "uniforms"];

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
    shader: { type: "shader", start: 0, shader: shader },
  };
  return padroes[tipo];
}

if (typeof module !== "undefined") {
  module.exports = { serializar: serializar, canonico: canonico, novoEfeito: novoEfeito, camadaPadrao: camadaPadrao };
}
