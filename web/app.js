// A página: o efeito vive aqui como objeto (`efeito`). Edições vivas (sliders) vão ao runtime e ao objeto;
// edições estruturais mudam o objeto e recarregam o JSON canônico no runtime (vfx_load_json mantém o frame).
// Só o botão Salvar (ou Ctrl+S) grava (PUT /vfx/<nome>.json); `salvo` é o texto canônico do último salvo ou carregado.
// Desfazer/refazer: pilha de textos do efeito. Uma edição viva (slider, cor) vira uma entrada quando para um instante.
var efeito = null, salvo = "", ARQUIVO = null, tocando = true, folhas = [], shaders = [];
var texturas3d = [];
var selecionada = -1; // camada selecionada (índice) ou -1
var trocasEmVoo = 0; // aplicar de abrir/irPara ainda não respondido: o efeito em `efeito` ainda não é o aceito (salvar espera)
var efeitoDoPainel = null; // o efeito que o painel e a timeline mostram; null antes do primeiro aplicar completo
var barraDeErro = document.getElementById("erro"), ultimoErro = "", pedidoImportacao = 0;
var cliqueAtivo = false, tabAtivo = false, remontagemPendente = null;
// Mesmo nome que o servidor aceita: minúsculas (o NTFS ignora a caixa) e fora dos nomes de dispositivo do Windows.
var NOME_VALIDO = /^(?!(con|nul|aux|prn|com[1-9]|lpt[1-9])$)[a-z_][a-z0-9_]{0,62}$/;

function mostrar(msg) {
  ultimoErro = msg || "";
  document.getElementById("erroTexto").textContent = formatarErroUI(ultimoErro);
  barraDeErro.style.display = ultimoErro ? "block" : "none";
  marcarCampo(ultimoErro);
}

function naoSalvo() { return naoSalvoEm(efeito, salvo); }

// Marca "● não salvo" na barra e um "*" no nome do arquivo no seletor.
function atualizarMarcador() {
  var sujo = naoSalvo();
  document.getElementById("naosalvo").hidden = !sujo;
  Array.from(document.getElementById("efeitos").options).forEach(function (o) {
    o.textContent = o.value + (o.value === ARQUIVO && sujo ? " *" : ""); // todas: o arquivo de antes perde o "*"
  });
  if (typeof atualizarBotoesHistorico === "function") atualizarBotoesHistorico();
}

function erroDoRuntime() { return Module.ccall("vfx_last_error", "string", [], []); }

function doisQuadros() {
  return new Promise(function (ok) { requestAnimationFrame(function () { requestAnimationFrame(ok); }); });
}

// Refaz o painel e a timeline para o efeito atual, inclusive após restaurar o objeto de uma edição recusada.
function remontarPainel(opcoes) {
  if (cliqueAtivo || tabAtivo) { remontagemPendente = { opcoes: opcoes }; return; }
  remontagemPendente = null;
  selecionada = selecaoValida(selecionada, efeito.layers.length);
  montarPainel(opcoes);
  montarTimeline(efeito, acoesDaTimeline);
  efeitoDoPainel = efeito;
}

function monitorarCliques(no) {
  if (!no || typeof no.addEventListener !== "function") return;
  no.addEventListener("mousedown", function (e) {
    if (e && e.target !== document.activeElement) cliqueAtivo = true;
  }, true);
}

function despacharRemontagem(agendar) {
  if (!remontagemPendente) return;
  var pend = remontagemPendente;
  remontagemPendente = null;
  agendar(function () { if (efeito && !cliqueAtivo && !tabAtivo) remontarPainel(pend.opcoes); });
}

function aoSoltarMouse() {
  if (!cliqueAtivo) return;
  cliqueAtivo = false;
  var porQuadro = typeof requestAnimationFrame === "function" ? requestAnimationFrame :
    (typeof setTimeout === "function" ? function (f) { setTimeout(f, 0); } : function (f) { Promise.resolve().then(f); });
  despacharRemontagem(porQuadro);
}

// Entrega o objeto ao runtime. completo = refaz também o painel e a timeline. false = aplicação superada ou recusada
// (se recusada, o erro fica na barra e o runtime segue com o efeito anterior).
async function aplicar(completo, opcoes) {
  var minha = geracao;
  if (completo) await carregarShaders(); // antes do runtime: se falhar, o runtime fica com o efeito anterior
  if (minha !== geracao) return false;
  var rc = Module.ccall("vfx_load_json", "number", ["string"], [serializar(efeito)]);
  mostrar(rc ? erroDoRuntime() : "");
  if (rc) return false;
  atualizarMarcador();
  if (!completo) return true;
  remontarPainel(opcoes);
  // shortcut: o shader compila no próximo desenho e dois quadros bastam (heurística; aba oculta só mostra o erro ao voltar). Melhorar com um sinal do runtime.
  await doisQuadros();
  if (minha === geracao) mostrar(erroDoRuntime());
  return true;
}

async function restaurarPainel(minha, motivo, opcoes) {
  var restaurou = await aplicar(true, opcoes).catch(function () { return false; });
  if (minha !== geracao) return;
  if (!restaurou) remontarPainel(opcoes);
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

// aplicar de uma troca de efeito (abrir ou irPara): enquanto não responde, salvar() não grava (N1).
function aplicarTroca() {
  trocasEmVoo++;
  return aplicar(true).finally(function () { trocasEmVoo--; });
}

// Uma abertura que supere a importação também pode precisar restaurar o documento atual.
function prepararImportacao(minha) {
  var anterior = emAbertura || { efeito: efeito, arquivo: ARQUIVO, salvo: salvo, selecionada: selecionada, documento: documento };
  emAbertura = { ...anterior, minha: minha, importando: true };
  selecionada = -1;
}

// Aplica um texto de efeito; se o runtime recusar, volta ao efeito de antes e mostra o motivo.
async function irPara(texto, importando) {
  var abrindo = emAbertura; // um abrir() que já gravou ARQUIVO e salvo (também o já superado por outro irPara em voo)
  var minha = ++geracao; // #12: um abrir() ainda em voo não pode terminar depois e sobrescrever este efeito (vale p/ importar e desfazer)
  document.getElementById("efeitos").value = ARQUIVO; // o abrir superado já não vai ressincronizar o seletor
  var atual = JSON.stringify(efeito);
  if (importando) prepararImportacao(minha);
  efeito = JSON.parse(texto);
  var ok = await aplicarTroca().catch(function (e) { if (minha === geracao) mostrar(e.message); return false; });
  if (minha !== geracao) return false; // superado: quem o superou decide o estado
  if (importando) {
    if (!ok) await restaurarAbertura(emAbertura, true);
    return ok;
  }
  if (ok && abrindo) { // o abrir foi superado: o arquivo e o salvo voltam a ser os de antes dele
    ARQUIVO = abrindo.arquivo;
    salvo = abrindo.salvo;
    document.getElementById("efeitos").value = ARQUIVO;
    atualizarMarcador();
  }
  emAbertura = null;
  if (ok) return true;
  if (abrindo && abrindo.importando) { await restaurarAbertura({ ...abrindo, minha: minha }, true); return false; }
  var motivo = ultimoErro;
  efeito = JSON.parse(atual);
  await restaurarPainel(minha, motivo);
  return false;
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

async function salvar() {
  if (!efeito) return;
  if (trocasEmVoo > 0) return mostrar("salvar: aguarde a troca de efeito terminar"); // N1: o efeito ainda não foi aceito pelo runtime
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

// Efeito vazio; só vai para o disco no Salvar. Se o runtime recusa (ou o aplicar lança), volta ao estado de antes
// (como irPara) e mostra o motivo: o painel segue no efeito de antes e as edições continuam valendo.
async function novo() {
  if (naoSalvo() && !confirm("Descartar as alterações não salvas?")) return;
  var nome = prompt("Nome do novo efeito (minúsculas, números e _):");
  if (nome === null) return;
  var minha = ++geracao; // #12: um abrir() iniciado durante a listagem (ou já em voo) vence esta navegação
  var antes = emAbertura || { efeito: efeito, arquivo: ARQUIVO, salvo: salvo, selecionada: selecionada }; // recusado: volta ao de antes do abrir em voo
  var nomes = await listarEfeitos();
  if (minha !== geracao) return;
  if (!NOME_VALIDO.test(nome) || nomes.indexOf(nome + ".json") >= 0) return mostrar("nome inválido (minúsculas, números e _) ou já existe: " + nome);
  emAbertura = null;
  ++documento; // a edição enfileirada não pode mexer no novo
  efeito = novoEfeito(nome);
  ARQUIVO = nome + ".json";
  salvo = "";
  selecionada = -1;
  var ok = await aplicar(true).catch(function (e) { if (minha === geracao) mostrar(e.message); return false; });
  if (minha !== geracao) return;
  if (ok) {
    limparTira();
    limparHistorico();
    await listarEfeitos();
    return;
  }
  await restaurarNovo(antes, minha);
}

async function restaurarNovo(antes, minha) {
  var motivo = ultimoErro;
  efeito = antes.efeito;
  ARQUIVO = antes.arquivo;
  salvo = antes.salvo;
  selecionada = antes.selecionada;
  document.getElementById("efeitos").value = ARQUIVO;
  await restaurarPainel(minha, motivo);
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

function nomeDaImportacao(id, nomes) {
  if (nomes.indexOf(id + ".json") < 0) return id;
  var nome = prompt("Já existe vfx/" + id + ".json. Nome para reimportar (minúsculas, números e _):");
  if (nome === null) return null;
  if (NOME_VALIDO.test(nome) && nomes.indexOf(nome + ".json") < 0) return nome;
  mostrar("nome inválido (minúsculas, números e _) ou já existe: " + nome);
  return null;
}

// Um .tscn importado vira efeito novo e só vai para o disco no Salvar.
async function importarGodot(caminho) {
  if (naoSalvo() && !confirm("Descartar as alterações não salvas?")) return;
  var id = caminho.split("/").pop().replace(/\.tscn$/, "").toLowerCase(), objeto;
  try {
    objeto = GodotImport.importarTscn(Module.FS.readFile(caminho, { encoding: "utf8" }), id, lerRecurso);
  } catch (e) {
    return mostrar(caminho + ": " + e.message);
  }
  if (!NOME_VALIDO.test(id)) return mostrar("nome inválido: " + id);
  var pedido = ++pedidoImportacao, ordem = geracao;
  var nomes = await listarEfeitos();
  if (pedido !== pedidoImportacao || ordem !== geracao) return;
  var nome = nomeDaImportacao(id, nomes);
  if (nome === null) return;
  objeto.id = nome;
  var aplicacao = irPara(serializar(objeto), true), minha = geracao;
  if (!(await aplicacao) || minha !== geracao) return;
  emAbertura = null;
  limparTira();
  ++documento; // as edições enfileiradas de antes do import não valem para o efeito importado
  ARQUIVO = nome + ".json";
  salvo = "";
  limparHistorico();
  await listarEfeitos();
}

// SSE: o servidor avisa cada arquivo que mudou em disco.
async function aoMudarEmDisco(nome) {
  var shader = /^shaders\/([^/]+)\.fs$/.exec(nome);
  if (shader) {
    invalidarShader(shader[1]);
    var falhou = null;
    await carregarShaders().catch(function (e) { falhou = e.message; }); // 404: o runtime segue com o shader de antes
    montarPainel();
    await doisQuadros();
    return mostrar(falhou || erroDoRuntime());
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
  // A seleção muda dentro da edição: se a guarda ignorar a edição ou o runtime recusar, ela não sai do lugar.
  deslocar: function (i, delta) {
    editar(function () {
      selecionada = selecaoAposDeslocar(selecionada, i, delta);
      efeito.layers.splice(i + delta, 0, efeito.layers.splice(i, 1)[0]);
    });
  },
  duplicar: function (i) {
    editar(function () {
      var copia = JSON.parse(JSON.stringify(efeito.layers[i]));
      efeito.layers.splice(i + 1, 0, copia);
      if (selecionada > i) selecionada++;
    });
  },
  remover: function (i) {
    editar(function () {
      selecionada = selecaoAposRemover(selecionada, i);
      efeito.layers.splice(i, 1);
    });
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

function teclaEmPainel(alvo) {
  return !!(alvo && typeof alvo.closest === "function" && alvo.closest("#painel, #timeline, #erro"));
}

// O runtime GLFW do Emscripten registra keydown/keypress/keyup em `window` com captura e cancela Tab/Backspace
// (além de repassar `t` para a cena); filtramos quando o foco está nos painéis da UI para preservar a digitação/Tab.
function isolarTeclasDoCanvas(win) {
  if (!win || typeof win.addEventListener !== "function") return;
  var orig = win.addEventListener;
  win.addEventListener = function (tipo, fn, opc) {
    if ((tipo !== "keydown" && tipo !== "keypress" && tipo !== "keyup") || opc !== true || typeof fn !== "function") {
      return orig.apply(win, arguments);
    }
    return orig.call(win, tipo, function (e) { if (!teclaEmPainel(e && e.target)) return fn.call(this, e); }, opc);
  };
}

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

function aoPressionarTab(e) {
  if (!e || e.key !== "Tab" || typeof setTimeout !== "function") return;
  tabAtivo = true;
  setTimeout(function () {
    tabAtivo = false;
    despacharRemontagem(function (f) { f(); });
  }, 0);
}

function ligarMonitorCliques() {
  var campos = document.getElementById("campos");
  monitorarCliques(campos);
  monitorarCliques(document.getElementById("timeline"));
  if (campos && typeof campos.addEventListener === "function") campos.addEventListener("keydown", aoPressionarTab, true);
  if (typeof window === "undefined" || typeof window.addEventListener !== "function") return;
  window.addEventListener("mouseup", aoSoltarMouse, true);
  window.addEventListener("pointercancel", aoSoltarMouse, true);
  window.addEventListener("blur", aoSoltarMouse);
}

function ligarControles() {
  document.getElementById("efeitos").onchange = function (e) {
    if (!naoSalvo() || confirm("Descartar as alterações não salvas?")) abrir(e.target.value);
    else e.target.value = ARQUIVO;
  };
  document.getElementById("novo").onclick = novo;
  document.getElementById("fecharErro").onclick = function () { mostrar(""); };
  document.getElementById("fundo").onchange = function (e) {
    Module.ccall("stage_set_background", null, ["number"], [e.target.selectedIndex]);
  };
  document.getElementById("alvo").onchange = function (e) {
    Module.ccall("stage_set_target", null, ["number"], [e.target.selectedIndex]);
  };
  document.getElementById("salvar").onclick = salvar;
  document.getElementById("desfazer").onclick = ACOES_DE_TECLA.desfazer;
  document.getElementById("refazer").onclick = ACOES_DE_TECLA.refazer;
  ligarMonitorCliques();
  document.addEventListener("keydown", aoTeclar);
  window.onbeforeunload = function (e) {
    if (!naoSalvo()) return;
    e.preventDefault();
    e.returnValue = "";
  };
  new EventSource("/events").onmessage = function (e) { return aoMudarEmDisco(e.data); };
}

function descobrirTexturas3d(fs) {
  var caminhos = [], codificador = new TextEncoder();
  function visitar(pasta) {
    fs.readdir(pasta).forEach(function (nome) {
      if (nome === "." || nome.includes("..") || nome.includes("\\")) return;
      var caminho = pasta + "/" + nome, relativo = caminho.slice("/sprites/".length);
      if (fs.isDir(fs.stat(caminho).mode)) visitar(caminho);
      else if (relativo.length > 4 && relativo.endsWith(".png") && codificador.encode(relativo).length < 64) {
        caminhos.push(relativo);
      }
    });
  }
  visitar("/sprites");
  return caminhos.sort();
}

async function iniciar() {
  folhas = Module.FS.readdir("/sprites").filter(terminaCom(".png")).map(function (a) { return a.slice(0, -4); }).sort();
  texturas3d = descobrirTexturas3d(Module.FS);
  shaders = (await buscarJson("/shaders/")).map(function (a) { return a.slice(0, -3); });
  ligarControles();
  montarImportar();
  acompanharQuadro();
  var nomes = await listarEfeitos();
  if (nomes.length) await abrir(nomes.indexOf("teste.json") < 0 ? nomes[0] : "teste.json");
  await listarEfeitos();
}
