// A página: o efeito vive aqui como objeto (`efeito`). Edições vivas (sliders) vão ao runtime e ao objeto;
// edições estruturais mudam o objeto e recarregam o JSON canônico no runtime (vfx_load_json mantém o frame).
// Só o botão Salvar (ou Ctrl+S) grava (PUT /vfx/<nome>.json); `salvo` é o texto canônico do último salvo ou carregado.
// Desfazer/refazer: pilha de textos do efeito. Uma edição viva (slider, cor) vira uma entrada quando para um instante.
var efeito = null, salvo = "", ARQUIVO = null, tocando = true, folhas = [], shaders = [];
var selecionada = -1; // camada selecionada (índice) ou -1
var geracao = 0, geracaoShaders = 0; // #12: só a última recarga (de abrir, ou de shaders) entrega o resultado
var emAbertura = null; // o abrir() que já gravou ARQUIVO e salvo e ainda não terminou: guarda os de antes (anterior)
var historico = novoHistorico(), pendente = null, fechamento = null, ocupadoHistorico = false;
var efeitoDoPainel = null; // o efeito que o painel e a timeline mostram; null antes do primeiro aplicar completo
var barraDeErro = document.getElementById("erro");
var PAUSA_DA_EDICAO_VIVA = 400; // ms sem mexer para a edição viva virar uma entrada da pilha
// Mesmo nome que o servidor aceita: minúsculas (o NTFS ignora a caixa) e fora dos nomes de dispositivo do Windows.
var NOME_VALIDO = /^(?!(con|nul|aux|prn|com[1-9]|lpt[1-9])$)[a-z_][a-z0-9_]{0,62}$/;

function mostrar(msg) {
  barraDeErro.textContent = msg;
  barraDeErro.style.display = msg ? "block" : "none";
  marcarCampo(msg);
}

function naoSalvo() { return naoSalvoEm(efeito, salvo); }

// Marca "● não salvo" na barra e um "*" no nome do arquivo no seletor.
function atualizarMarcador() {
  var sujo = naoSalvo();
  document.getElementById("naosalvo").hidden = !sujo;
  Array.from(document.getElementById("efeitos").options).forEach(function (o) {
    o.textContent = o.value + (o.value === ARQUIVO && sujo ? " *" : ""); // todas: o arquivo de antes perde o "*"
  });
}

function erroDoRuntime() { return Module.ccall("vfx_last_error", "string", [], []); }

function doisQuadros() {
  return new Promise(function (ok) { requestAnimationFrame(function () { requestAnimationFrame(ok); }); });
}

// Nome do shader de uma camada: shader e screen (com shader), ou o material.shader de uma particles3d. Senão, null.
function shaderDaCamada(camada) {
  if (camada.type === "shader" || (camada.type === "screen" && camada.shader)) return camada.shader;
  if (camada.type === "particles3d" && camada.material && camada.material.shader) return camada.material.shader;
  return null;
}

// Busca o fonte de cada shader usado pelas camadas e entrega ao runtime (compila no próximo desenho).
// Chamada superada por outra (geracaoShaders) não entrega nada: a mais nova já busca os seus shaders (#12).
async function carregarShaders() {
  var minha = ++geracaoShaders, vistos = {};
  for (var camada of efeito.layers) {
    var nome = shaderDaCamada(camada);
    if (!nome || vistos[nome]) continue;
    vistos[nome] = true;
    var resp = await fetch("/shaders/" + encodeURIComponent(nome) + ".fs", { cache: "no-store" });
    if (minha !== geracaoShaders) return;
    if (!resp.ok) throw new Error("shaders/" + nome + ".fs: HTTP " + resp.status);
    var fonte = await resp.text();
    if (minha !== geracaoShaders) return;
    Module.ccall("vfx_load_shader", "number", ["string", "string"], [nome, fonte]);
  }
}

// Refaz o painel e a timeline para o efeito atual. aplicar(true) chama quando o runtime aceita; se o restauro de uma
// edição que falhou não chega lá, mudarAgora e irPara chamam: o painel de antes tem closures sobre o objeto que já saiu.
function remontarPainel() {
  selecionada = selecaoValida(selecionada, efeito.layers.length);
  montarPainel();
  montarTimeline(efeito, acoesDaTimeline);
  efeitoDoPainel = efeito;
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
  remontarPainel();
  // shortcut: o shader compila no próximo desenho e dois quadros bastam (heurística; aba oculta só mostra o erro ao voltar). Melhorar com um sinal do runtime.
  await doisQuadros();
  mostrar(erroDoRuntime());
  return true;
}

// Edições (mudar) rodam uma por vez, na ordem em que começaram: a falha de uma (que volta ao objeto de antes)
// não apaga a que já deu certo (M2), e um desfazer em voo só lê a pilha depois da entrada da edição (M2b).
var filaDeEdicoes = Promise.resolve();
// Vivas feitas enquanto uma edição está em voo (de mudarAgora até o resultado). Se ela falha e o objeto volta ao de
// antes, essas vivas são refeitas nele. null fora de uma edição em voo.
var vivasEmVoo = null;

// Muda o objeto e aplica; se o runtime recusar, volta ao objeto de antes e mostra o motivo.
// `pilha`: a edição entra no histórico agora (as vivas entram por antesDaEdicaoViva).
function mudar(mudanca, completo, pilha) {
  if (efeitoDoPainel && efeito !== efeitoDoPainel) return Promise.resolve(); // abrir em voo: o painel ainda é do efeito de antes
  var vez = filaDeEdicoes.then(function () { return mudarAgora(mudanca, completo, pilha); });
  filaDeEdicoes = vez.catch(function () {});
  return vez;
}

async function mudarAgora(mudanca, completo, pilha) {
  var antes = JSON.stringify(efeito), motivo;
  vivasEmVoo = [];
  mudanca();
  var base = pendente; // depois de mudanca(), que fecha a viva anterior: só uma viva que começa em voo muda `pendente` daqui em diante
  try {
    if (await aplicar(completo)) {
      if (pilha) empilharEstado(historico, antes);
      vivasEmVoo = null;
      return;
    }
    motivo = barraDeErro.textContent;
  } catch (e) {
    motivo = e.message;
  }
  efeito = JSON.parse(antes);
  if (pendente !== base) pendente = antes; // a viva que começou em voo tem o estado de A: o de antes de A entra no seu lugar
  vivasEmVoo.forEach(function (refazer) { refazer(efeito); });
  vivasEmVoo = null;
  var restaurou = await aplicar(true).catch(function () { return false; }); // se deu certo, aplicar já refez o painel
  if (!restaurou) remontarPainel(); // o painel de antes já não vale (mesmo se o restauro falhou): a guarda não pode travar as edições
  mostrar(motivo);
}

// Edição estrutural: fecha a edição viva em curso e entra na pilha por si. O fechamento roda na vez da edição (na fila),
// para a viva que a precede já ter sido aplicada e entrar na pilha antes desta.
function editar(mudanca) {
  return mudar(function () { fecharEdicaoViva(); mudanca(); }, true, true);
}

// Edição que não refaz o painel (seed, curva, gradiente, cor): conta como edição viva. O snapshot é tirado na vez
// dela na fila: uma edição em voo antes dela ainda pode mudar ou reverter o objeto.
function editarLeve(mudanca) {
  return mudar(function () { antesDaEdicaoViva(); mudanca(); }, false, false);
}

// Edição viva (arrastar um slider, mexer numa cor): guarda o estado de antes da primeira mudança. A pausa de
// PAUSA_DA_EDICAO_VIVA ms depois da última fecha a edição, que então vira uma entrada da pilha.
function antesDaEdicaoViva() {
  if (pendente === null) pendente = JSON.stringify(efeito);
  clearTimeout(fechamento);
  fechamento = setTimeout(fecharNaFila, PAUSA_DA_EDICAO_VIVA);
}

// Edição viva no objeto (camada i): `mudanca` é refeita no objeto que volta, se a edição em voo falhar (mudarAgora).
function guardarViva(i, mudanca) {
  if (vivasEmVoo) vivasEmVoo.push(function (obj) { if (obj.layers[i]) mudanca(obj.layers[i]); });
}

// A pausa fecha a viva na fila: com uma edição em voo, espera por ela (que pode falhar e refazer a viva).
function fecharNaFila() {
  filaDeEdicoes = filaDeEdicoes.then(fecharEdicaoViva);
}

function fecharEdicaoViva() {
  clearTimeout(fechamento);
  fechamento = null;
  // a viva é comparada com o que o painel mostra (o de antes, se um abrir está em voo)
  if (pendente !== null && pendente !== JSON.stringify(efeitoDoPainel || efeito)) empilharEstado(historico, pendente);
  pendente = null;
}

// Efeito novo ou carregado: a pilha começa vazia.
function limparHistorico() {
  clearTimeout(fechamento);
  fechamento = null;
  pendente = null;
  historico = novoHistorico();
}

// Aplica um texto de efeito; se o runtime recusar, volta ao efeito de antes e mostra o motivo.
async function irPara(texto) {
  var abrindo = emAbertura && emAbertura.minha === geracao ? emAbertura : null; // um abrir() que já gravou ARQUIVO e salvo
  var minha = ++geracao; // #12: um abrir() ainda em voo não pode terminar depois e sobrescrever este efeito (vale p/ importar e desfazer)
  document.getElementById("efeitos").value = ARQUIVO; // o abrir superado já não vai ressincronizar o seletor
  var atual = JSON.stringify(efeito);
  efeito = JSON.parse(texto);
  var ok = await aplicar(true).catch(function (e) { mostrar(e.message); return false; });
  if (ok && abrindo && minha === geracao) { // o abrir foi superado: o arquivo e o salvo voltam a ser os de antes dele
    ARQUIVO = abrindo.arquivo;
    salvo = abrindo.salvo;
    emAbertura = null;
    document.getElementById("efeitos").value = ARQUIVO;
    atualizarMarcador();
  }
  if (ok) return true;
  var motivo = barraDeErro.textContent;
  efeito = JSON.parse(atual);
  var restaurou = await aplicar(true).catch(function () { return false; }); // se deu certo, aplicar já refez o painel
  if (!restaurou) remontarPainel(); // o painel de antes já não vale (mesmo se o restauro falhou): a guarda não pode travar as edições
  mostrar(motivo);
  return false;
}

// Desfazer e refazer: o topo da pilha vira o efeito e só então sai dela (o atual vai para a outra pilha).
// Uma por vez: enquanto uma aplica, a tecla seguinte é ignorada. Entra na fila de edições: nenhuma edição aplica no meio (M2b).
async function andarHistorico(lado) {
  if (ocupadoHistorico) return;
  ocupadoHistorico = true;
  try {
    var vez = filaDeEdicoes.then(function () { return andarAgora(lado); });
    filaDeEdicoes = vez.catch(function () {});
    await vez;
  } finally {
    ocupadoHistorico = false;
  }
}

// Na vez do desfazer na fila: uma edição em voo (pilha=true) já pôs a sua entrada na pilha antes de a pilha ser lida.
async function andarAgora(lado) {
  fecharEdicaoViva();
  var abrindo = emAbertura && emAbertura.minha === geracao ? emAbertura : null; // o desfazer supera este abrir: o "atual" é o de antes dele
  var texto = proximoEstado(historico, lado), atual = JSON.stringify(abrindo ? abrindo.efeito : efeito);
  if (texto !== null && await irPara(texto)) andarEstado(historico, lado, atual);
}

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
  atualizarMarcador();
  return nomes;
}

// JSON inválido (ou recusado pelo runtime) mantém o efeito anterior e mostra o erro. Só a última requisição vale (#12):
// uma recarga superada não entrega texto, não mostra erro e não restaura o estado de antes.
async function abrir(nome) {
  var minha = ++geracao, anterior = { minha: minha, efeito: efeito, salvo: salvo, arquivo: ARQUIVO, selecionada: selecionada };
  try {
    var resp = await fetch("/vfx/" + nome, { cache: "no-store" });
    if (minha !== geracao) return;
    if (!resp.ok) throw new Error("HTTP " + resp.status);
    var texto = await resp.text();
    if (minha !== geracao) return;
    efeito = JSON.parse(texto);
    salvo = canonico(texto);
    ARQUIVO = nome;
    selecionada = -1;
    emAbertura = anterior; // até terminar: um irPara que superar este abrir devolve ARQUIVO e salvo de antes
    if (await aplicar(true)) {
      if (minha === geracao) { limparHistorico(); emAbertura = null; }
      return;
    }
  } catch (e) {
    if (minha === geracao) mostrar("vfx/" + nome + ": " + e.message);
  }
  if (minha !== geracao) return;
  efeito = anterior.efeito;
  salvo = anterior.salvo;
  ARQUIVO = anterior.arquivo;
  selecionada = anterior.selecionada;
  document.getElementById("efeitos").value = ARQUIVO;
  emAbertura = null;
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
  ++geracao; // #12: um abrir() ainda em voo não pode terminar depois e sobrescrever este efeito
  efeito = novoEfeito(nome);
  ARQUIVO = nome + ".json";
  salvo = "";
  selecionada = -1;
  await aplicar(true);
  limparHistorico();
  await listarEfeitos();
}

// Seletor "Importar Godot": os .tscn de sprites/demo (os prefabs e a cena do VFX_Sparks).
function montarImportar() {
  var seletor = document.getElementById("importar");
  var caminhos = Module.FS.readdir("/sprites/demo/Prefabs").filter(terminaCom(".tscn"))
    .map(function (a) { return "/sprites/demo/Prefabs/" + a; });
  caminhos.push("/sprites/demo/Scenes/VFX_Sparks.tscn");
  seletor.append(new Option("Importar Godot", ""));
  caminhos.forEach(function (c) { seletor.append(new Option(c.split("/").pop(), c)); });
  seletor.onchange = function (e) {
    var c = e.target.value;
    e.target.value = "";
    if (c) importarGodot(c);
  };
}

// Leitor de res:// para o importador (os .tres de shader): o caminho relativo a sprites/demo, no FS do wasm.
function lerRecurso(res) {
  return Module.FS.readFile("/sprites/demo/" + res.replace("res://", ""), { encoding: "utf8" });
}

// Um .tscn importado vira efeito novo, como Novo: só vai para o disco no Salvar, e não sobrescreve um arquivo existente.
async function importarGodot(caminho) {
  if (naoSalvo() && !confirm("Descartar as alterações não salvas?")) return;
  var id = caminho.split("/").pop().replace(/\.tscn$/, "").toLowerCase(), objeto;
  try {
    objeto = GodotImport.importarTscn(Module.FS.readFile(caminho, { encoding: "utf8" }), id, lerRecurso);
  } catch (e) {
    return mostrar(caminho + ": " + e.message);
  }
  if (!NOME_VALIDO.test(id)) return mostrar("nome inválido: " + id);
  var nomes = await listarEfeitos();
  if (nomes.indexOf(id + ".json") >= 0) return mostrar("já existe vfx/" + id + ".json");
  if (!(await irPara(serializar(objeto)))) return; // o runtime recusou: irPara volta ao efeito de antes e mostra o motivo
  ARQUIVO = id + ".json";
  salvo = "";
  selecionada = -1;
  limparHistorico();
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

// Seleciona a camada i: a barra fica destacada e a seção dela (e só ela) abre no painel. `rolar` leva o painel
// até a seção; o resumo do próprio painel não rola (quem abriu já a está vendo).
function selecionar(i, rolar) {
  selecionada = i;
  atualizarSelecao();
  abrirSecoes(i);
  if (rolar) rolarAte(i);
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
    selecionada = selecaoAposDeslocar(selecionada, i, delta);
    editar(function () { efeito.layers.splice(i + delta, 0, efeito.layers.splice(i, 1)[0]); });
  },
  remover: function (i) {
    selecionada = selecaoAposRemover(selecionada, i);
    editar(function () { efeito.layers.splice(i, 1); });
  },
  adicionar: function (tipo) {
    // Dentro da vez da fila: o índice é lido depois do push, e uma edição em voo antes dela já está no efeito.
    editar(function () {
      efeito.layers.push(camadaPadrao(tipo, folhas[0], shaders[0]));
      selecionada = efeito.layers.length - 1;
    });
  },
  selecionar: function (i) { selecionar(i, true); },
};

// Teclas: o que cada ação faz (acaoDoTeclado, em efeito.js, decide qual é).
var ACOES_DE_TECLA = {
  salvar: function () {
    document.activeElement.blur(); // um campo com edição pendente fecha antes de gravar
    return salvar();
  },
  desfazer: function () { return andarHistorico("desfazer"); },
  refazer: function () { return andarHistorico("refazer"); },
  alternar: function () { acoesDaTimeline.alternar(); },
  "passo-1": function () { acoesDaTimeline.passo(-1); },
  "passo+1": function () { acoesDaTimeline.passo(1); },
};

function aoTeclar(e) {
  var acao = acaoDoTeclado(e, { tag: e.target.tagName, tipo: e.target.type });
  if (!acao) return;
  e.preventDefault();
  ACOES_DE_TECLA[acao]();
}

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
  document.getElementById("fundo").onchange = function (e) {
    Module.ccall("stage_set_background", null, ["number"], [e.target.selectedIndex]);
  };
  document.getElementById("alvo").onchange = function (e) {
    Module.ccall("stage_set_target", null, ["number"], [e.target.selectedIndex]);
  };
  document.getElementById("salvar").onclick = salvar;
  document.addEventListener("keydown", aoTeclar);
  window.onbeforeunload = function (e) {
    if (!naoSalvo()) return;
    e.preventDefault();
    e.returnValue = "";
  };
  new EventSource("/events").onmessage = function (e) { aoMudarEmDisco(e.data); };
}

async function iniciar() {
  folhas = Module.FS.readdir("/sprites").filter(terminaCom(".png")).map(function (a) { return a.slice(0, -4); }).sort();
  shaders = (await buscarJson("/shaders/")).map(function (a) { return a.slice(0, -3); });
  ligarControles();
  montarImportar();
  acompanharQuadro();
  var nomes = await listarEfeitos();
  if (nomes.length) await abrir(nomes.indexOf("teste.json") < 0 ? nomes[0] : "teste.json");
  await listarEfeitos();
}
