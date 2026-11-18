// Carga dos shaders: a máquina geracaoShaders e as funções que buscam o fonte de cada shader das camadas e o entregam ao runtime.
// Script clássico: carregarShaders lê o global efeito de app.js na hora da chamada.

var geracaoShaders = 0; // #12: só a última recarga de shaders entrega o resultado
var shadersEmCache = Object.create(null);

function invalidarShader(nome) { delete shadersEmCache[nome]; }

// Nome do shader de uma camada: shader e screen (com shader), ou o material.shader de uma particles3d. Senão, null.
function shaderDaCamada(camada) {
  if (camada.type === "shader" || (camada.type === "screen" && camada.shader)) return camada.shader;
  if (camada.type === "particles3d" && camada.material && camada.material.shader) return camada.material.shader;
  return null;
}

var cargaDeShaders = Promise.resolve(); // a carga mais nova: a superada espera por ela

// Busca o fonte de cada shader usado pelas camadas e entrega ao runtime (compila no próximo desenho).
// Chamada superada por outra (geracaoShaders) não entrega nada (#12) e termina junto com a mais nova (com o erro dela):
// quem a esperava entrega ao runtime o efeito atual, cujos shaders são os da mais nova.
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
