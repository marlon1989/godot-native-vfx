var geracaoShaders = 0;
var shadersEmCache = Object.create(null);
var shadersPendentes = Object.create(null);

function invalidarShader(nome) {
  delete shadersEmCache[nome];
  delete shadersPendentes[nome];
}

function shaderDaCamada(camada) {
  if (camada.type === "shader" || (camada.type === "screen" && camada.shader)) return camada.shader;
  if (camada.type === "particles3d" && camada.material && camada.material.shader) return camada.material.shader;
  return null;
}

function shaderAusente(nome) {
  return Module.ccall("vfx_shader_missing", "number", ["string"], [nome]) !== 0;
}

function instalarShader(nome, fonte, minha) {
  if (minha !== geracaoShaders) return;
  var rc = Module.ccall("vfx_load_shader", "number", ["string", "string"], [nome, fonte]);
  if (minha !== geracaoShaders) return;
  if (rc === 0) {
    shadersEmCache[nome] = fonte;
    delete shadersPendentes[nome];
  } else {
    shadersPendentes[nome] = fonte;
  }
}

function reinstalarPendentes() {
  var pendentes = shadersPendentes;
  var falhou = false;
  shadersPendentes = Object.create(null);
  for (var nome in pendentes) {
    var fonte = pendentes[nome];
    var rc = Module.ccall("vfx_load_shader", "number", ["string", "string"], [nome, fonte]);
    if (rc === 0) shadersEmCache[nome] = fonte;
    else falhou = true;
  }
  return falhou;
}

var cargaDeShaders = Promise.resolve();

function carregarShaders() {
  shadersPendentes = Object.create(null);
  cargaDeShaders = buscarShaders(++geracaoShaders);
  return cargaDeShaders;
}

async function buscarShaders(minha) {
  var vistos = Object.create(null);
  for (var camada of efeito.layers) {
    var nome = shaderDaCamada(camada);
    if (!nome || vistos[nome]) continue;
    vistos[nome] = true;
    if (nome in shadersEmCache) {
      if (shaderAusente(nome)) instalarShader(nome, shadersEmCache[nome], minha);
      continue;
    }
    var resp = await fetch("/shaders/" + encodeURIComponent(nome) + ".fs", { cache: "no-store" });
    if (minha !== geracaoShaders) return cargaDeShaders;
    if (!resp.ok) throw new Error("shaders/" + nome + ".fs: HTTP " + resp.status);
    var fonte = await resp.text();
    if (minha !== geracaoShaders) return cargaDeShaders;
    instalarShader(nome, fonte, minha);
  }
}
