// A página: o efeito vive aqui como objeto (`efeito`). Edições vivas (sliders) vão ao runtime e ao objeto;
// edições estruturais mudam o objeto e recarregam o JSON canônico no runtime (vfx_load_json mantém o frame).
// Só o botão Salvar grava (PUT /vfx/<nome>.json); `salvo` é o texto canônico do último salvo ou carregado.
var efeito = null, salvo = "", ARQUIVO = null, tocando = true, folhas = [], shaders = [];
var barraDeErro = document.getElementById("erro");
// Mesmo nome que o servidor aceita: minúsculas (o NTFS ignora a caixa) e fora dos nomes de dispositivo do Windows.
var NOME_VALIDO = /^(?!(con|nul|aux|prn|com[1-9]|lpt[1-9])$)[a-z_][a-z0-9_]{0,62}$/;

function mostrar(msg) {
  barraDeErro.textContent = msg;
  barraDeErro.style.display = msg ? "block" : "none";
}

function naoSalvo() { return efeito !== null && serializar(efeito) !== salvo; }

function atualizarMarcador() { document.getElementById("naosalvo").hidden = !naoSalvo(); }

function erroDoRuntime() { return Module.ccall("vfx_last_error", "string", [], []); }

function doisQuadros() {
  return new Promise(function (ok) { requestAnimationFrame(function () { requestAnimationFrame(ok); }); });
}

// Busca o fonte de cada shader usado pelas camadas e entrega ao runtime (compila no próximo desenho).
async function carregarShaders() {
  var vistos = {};
  for (var camada of efeito.layers) {
    if (camada.type !== "shader" || vistos[camada.shader]) continue;
    vistos[camada.shader] = true;
    var resp = await fetch("/shaders/" + encodeURIComponent(camada.shader) + ".fs", { cache: "no-store" });
    if (!resp.ok) throw new Error("shaders/" + camada.shader + ".fs: HTTP " + resp.status);
    Module.ccall("vfx_load_shader", "number", ["string", "string"], [camada.shader, await resp.text()]);
  }
}

// Entrega o objeto ao runtime. completo = refaz também o painel e a timeline. false = o runtime recusou
// (o erro fica na barra e o runtime segue com o efeito anterior).
async function aplicar(completo) {
  if (completo) await carregarShaders(); // antes do runtime: se falhar, o runtime fica com o efeito anterior
  var rc = Module.ccall("vfx_load_json", "number", ["string"], [serializar(efeito)]);
  mostrar(rc ? erroDoRuntime() : "");
  if (rc) return false;
  atualizarMarcador();
  if (!completo) return true;
  montarPainel();
  montarTimeline(efeito, acoesDaTimeline);
  // shortcut: o shader compila no próximo desenho e dois quadros bastam (heurística; aba oculta só mostra o erro ao voltar). Melhorar com um sinal do runtime.
  await doisQuadros();
  mostrar(erroDoRuntime());
  return true;
}

// Muda o objeto e aplica; se o runtime recusar, volta ao objeto de antes e mostra o motivo.
async function mudar(mudanca, completo) {
  var antes = JSON.stringify(efeito), motivo;
  mudanca();
  try {
    if (await aplicar(completo)) return;
    motivo = barraDeErro.textContent;
  } catch (e) {
    motivo = e.message;
  }
  efeito = JSON.parse(antes);
  await aplicar(true).catch(function () {}); // o painel e a timeline voltam a apontar para o objeto que vale
  mostrar(motivo);
}

function editar(mudanca) { return mudar(mudanca, true); }

function editarLeve(mudanca) { return mudar(mudanca, false); }

async function buscarJson(url) {
  var resp = await fetch(url, { cache: "no-store" });
  if (!resp.ok) throw new Error(url + ": HTTP " + resp.status);
  return resp.json();
}

// Preenche o seletor com os efeitos do servidor, mais o aberto se ainda não foi salvo.
async function listarEfeitos() {
  var nomes = await buscarJson("/vfx/");
  if (ARQUIVO && nomes.indexOf(ARQUIVO) < 0) nomes.push(ARQUIVO);
  var seletor = document.getElementById("efeitos");
  seletor.innerHTML = "";
  nomes.forEach(function (n) { seletor.append(new Option(n, n)); });
  seletor.value = ARQUIVO;
  return nomes;
}

// JSON inválido (ou recusado pelo runtime) mantém o efeito anterior e mostra o erro.
async function abrir(nome) {
  var anterior = { efeito: efeito, salvo: salvo, arquivo: ARQUIVO };
  try {
    var resp = await fetch("/vfx/" + nome, { cache: "no-store" });
    if (!resp.ok) throw new Error("HTTP " + resp.status);
    var texto = await resp.text();
    efeito = JSON.parse(texto);
    salvo = canonico(texto);
    ARQUIVO = nome;
    if (await aplicar(true)) return;
  } catch (e) {
    mostrar("vfx/" + nome + ": " + e.message);
  }
  efeito = anterior.efeito;
  salvo = anterior.salvo;
  ARQUIVO = anterior.arquivo;
  document.getElementById("efeitos").value = ARQUIVO;
}

async function salvar() {
  if (!efeito) return;
  var texto = serializar(efeito), anterior = salvo;
  salvo = texto; // antes do PUT: o eco do SSE pode chegar antes da resposta
  try {
    var resp = await fetch("/vfx/" + ARQUIVO, { method: "PUT", body: texto + "\n" });
    if (!resp.ok) throw new Error("HTTP " + resp.status);
    await listarEfeitos();
  } catch (e) {
    salvo = anterior;
    mostrar("salvar vfx/" + ARQUIVO + ": " + e.message);
  }
  atualizarMarcador();
}

// Efeito vazio; só vai para o disco no Salvar.
async function novo() {
  if (naoSalvo() && !confirm("Descartar as alterações não salvas?")) return;
  var nome = prompt("Nome do novo efeito (minúsculas, números e _):");
  if (nome === null) return;
  var nomes = await listarEfeitos();
  if (!NOME_VALIDO.test(nome) || nomes.indexOf(nome + ".json") >= 0) return mostrar("nome inválido (minúsculas, números e _) ou já existe: " + nome);
  efeito = novoEfeito(nome);
  ARQUIVO = nome + ".json";
  salvo = "";
  await aplicar(true);
  await listarEfeitos();
}

// SSE: o servidor avisa cada arquivo que mudou em disco.
async function aoMudarEmDisco(nome) {
  if (nome.indexOf("shaders/") === 0) {
    await carregarShaders();
    montarPainel();
    await doisQuadros();
    return mostrar(erroDoRuntime());
  }
  if (nome !== ARQUIVO) return;
  try {
    var resp = await fetch("/vfx/" + nome, { cache: "no-store" });
    var disco = canonico(await resp.text());
    if (disco === salvo) return; // o nosso próprio Salvar, ou um toque sem mudança
    if (naoSalvo()) return mostrar("vfx/" + nome + " mudou em disco; suas alterações não salvas foram mantidas");
  } catch (e) {
    return mostrar("vfx/" + nome + ": " + e.message);
  }
  await abrir(nome);
}

function buscar(frame) { Module.ccall("vfx_seek", null, ["number"], [frame]); }

function pausar() {
  Module.ccall("vfx_pause", null, [], []);
  tocando = false;
}

var acoesDaTimeline = {
  tocando: function () { return tocando; },
  alternar: function () {
    if (tocando) return pausar();
    Module.ccall("vfx_play", null, ["number"], [1]);
    tocando = true;
  },
  passo: function (delta) {
    pausar();
    buscar(Module.ccall("vfx_frame", "number", [], []) + delta);
  },
  buscar: buscar,
  mover: function (i, start) { editar(function () { efeito.layers[i].start = start; }); },
  deslocar: function (i, delta) {
    editar(function () { efeito.layers.splice(i + delta, 0, efeito.layers.splice(i, 1)[0]); });
  },
  remover: function (i) { editar(function () { efeito.layers.splice(i, 1); }); },
  adicionar: function (tipo) {
    editar(function () { efeito.layers.push(camadaPadrao(tipo, folhas[0], shaders[0])); });
  },
};

function acompanharQuadro() {
  atualizarCabeca(Module.ccall("vfx_frame", "number", [], []), efeito ? efeito.duration : 0, tocando);
  requestAnimationFrame(acompanharQuadro);
}

function terminaCom(sufixo) {
  return function (arquivo) { return arquivo.slice(-sufixo.length) === sufixo; };
}

function ligarControles() {
  document.getElementById("efeitos").onchange = function (e) {
    if (!naoSalvo() || confirm("Descartar as alterações não salvas?")) abrir(e.target.value);
    else e.target.value = ARQUIVO;
  };
  document.getElementById("novo").onclick = novo;
  window.onbeforeunload = function (e) {
    if (!naoSalvo()) return;
    e.preventDefault();
    e.returnValue = "";
  };
  document.getElementById("salvar").onclick = salvar;
  new EventSource("/events").onmessage = function (e) { aoMudarEmDisco(e.data); };
}

async function iniciar() {
  folhas = Module.FS.readdir("/sprites").filter(terminaCom(".png")).map(function (a) { return a.slice(0, -4); }).sort();
  shaders = (await buscarJson("/shaders/")).map(function (a) { return a.slice(0, -3); });
  ligarControles();
  acompanharQuadro();
  var nomes = await listarEfeitos();
  if (nomes.length) await abrir(nomes.indexOf("teste.json") < 0 ? nomes[0] : "teste.json");
  await listarEfeitos();
}
