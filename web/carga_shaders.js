var geracaoShaders = 0;
var shadersEmCache = Object.create(null);

function invalidarShader(nome) { delete shadersEmCache[nome]; }

function shaderDaCamada(camada) {
  if (camada.type === "shader" || (camada.type === "screen" && camada.shader)) return camada.shader;
  if (camada.type === "particles3d" && camada.material && camada.material.shader) return camada.material.shader;
  return null;
}

var cargaDeShaders = Promise.resolve();

function carregarShaders() {
  cargaDeShaders = buscarShaders(++geracaoShaders);
  return cargaDeShaders;
}

async function buscarShaders(minha) {
  var vistos = Object.create(null);
  for (var camada of efeito.layers) {
    var nome = shaderDaCamada(camada);
    if (!nome || vistos[nome] || nome in shadersEmCache) continue;
    vistos[nome] = true;
    var resp = await fetch("/shaders/" + encodeURIComponent(nome) + ".fs", { cache: "no-store" });
    if (minha !== geracaoShaders) return cargaDeShaders;
    if (!resp.ok) throw new Error("shaders/" + nome + ".fs: HTTP " + resp.status);
    var fonte = await resp.text();
    if (minha !== geracaoShaders) return cargaDeShaders;
    var rc = Module.ccall("vfx_load_shader", "number", ["string", "string"], [nome, fonte]);
    if (rc === 0 && minha === geracaoShaders) shadersEmCache[nome] = fonte;
  }
}
