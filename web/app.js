var efeito = null, salvo = "", ARQUIVO = null, tocando = true, folhas = [], shaders = [];
var texturas3d = [];
var selecionada = -1;
var trocasEmVoo = 0, salvandoEmVoo = 0, novosEmVoo = 0, gravacaoFalhou = false;
var efeitoDoPainel = null;
var barraDeErro = document.getElementById("erro"), ultimoErro = "", pedidoImportacao = 0;
var cliqueAtivo = false, tabAtivo = false, remontagemPendente = null;
var orbitaCamera = null;
var NOME_VALIDO = /^(?!(con|nul|aux|prn|com[1-9]|lpt[1-9])$)[a-z_][a-z0-9_]{0,62}$/;

function mostrar(msg) {
  ultimoErro = msg || "";
  if (typeof erroAtualEhRuntime !== "undefined") erroAtualEhRuntime = false;
  document.getElementById("erroTexto").textContent = formatarErroUI(ultimoErro);
  barraDeErro.style.display = ultimoErro ? "block" : "none";
  marcarCampo(ultimoErro);
}

function naoSalvo() { return naoSalvoEm(efeito, salvo); }

function ajustarTopoPainel() {
  var painel = document.getElementById("painel");
  if (!painel || typeof painel.querySelector !== "function") return;
  var topo = painel.querySelector(".topo-fixo");
  if (topo) painel.style.scrollPaddingTop = topo.offsetHeight + "px";
}

function atualizarMarcador() {
  if (typeof atualizarMarcoImpacto === "function") atualizarMarcoImpacto();
  var sujo = naoSalvo();
  document.getElementById("naosalvo").hidden = !sujo;
  Array.from(document.getElementById("efeitos").options).forEach(function (o) {
    o.textContent = o.value + (o.value === ARQUIVO && sujo ? " *" : "");
  });
  if (typeof atualizarBotoesHistorico === "function") atualizarBotoesHistorico();
  ajustarTopoPainel();
}

function erroDoRuntime() { return Module.ccall("vfx_last_error", "string", [], []); }

function remontarPainel(opcoes) {
  if (cliqueAtivo || tabAtivo) { remontagemPendente = { opcoes: opcoes }; return; }
  remontagemPendente = null;
  selecionada = selecaoValida(selecionada, efeito.layers.length);
  montarPainel(opcoes);
  montarTimeline(efeito, acoesDaTimeline);
  efeitoDoPainel = efeito;
}

function enviarCameraOrbita() {
  if (!orbitaCamera || typeof CameraOrbita === "undefined") return;
  var tipos = ["number", "number", "number"];
  Module.ccall("vfx_view_camera_pos", null, tipos, CameraOrbita.posicaoDaOrbita(orbitaCamera));
  Module.ccall("vfx_view_camera_target", null, tipos, orbitaCamera.target);
}

function refletirModoCamera() {
  var seletor = document.getElementById("cameraModo"), botao = document.getElementById("resetarCamera");
  var canvas = document.getElementById("canvas");
  if (seletor) seletor.value = orbitaCamera ? "orbita" : "fixa";
  if (botao) botao.hidden = !orbitaCamera;
  if (canvas && canvas.classList) {
    if (orbitaCamera) canvas.classList.add("orbita");
    else canvas.classList.remove("orbita");
  }
  ajustarTopoPainel();
}

function definirModoCamera(modo) {
  if (typeof CameraOrbita === "undefined") return;
  var atual = emAbertura ? emAbertura.efeito : efeito;
  if (modo === "orbita" && CameraOrbita.temCamada3d(atual)) {
    if (!orbitaCamera) {
      orbitaCamera = CameraOrbita.criarOrbita(atual.camera);
      enviarCameraOrbita();
    }
  } else if (orbitaCamera) {
    orbitaCamera = null;
    cancelarArrasteCamera();
    Module.ccall("vfx_view_camera_reset", null, [], []);
  }
  refletirModoCamera();
}

function atualizarDisponibilidadeDaCamera(disponivel) {
  var seletor = document.getElementById("cameraModo");
  if (seletor) {
    seletor.disabled = !disponivel;
    seletor.title = disponivel ? "" : "Disponível em efeitos com camadas 3D";
  }
  if (!disponivel && orbitaCamera) definirModoCamera("fixa");
}

function reaplicarCameraOrbita(trocaDeEfeito) {
  if (typeof CameraOrbita === "undefined") return;
  var disponivel = CameraOrbita.temCamada3d(efeito);
  if (!trocaDeEfeito) atualizarDisponibilidadeDaCamera(disponivel);
  if (disponivel) enviarCameraOrbita();
}

function resetarCamera() {
  if (!orbitaCamera || typeof CameraOrbita === "undefined") return;
  var atual = emAbertura ? emAbertura.efeito : efeito;
  orbitaCamera = CameraOrbita.criarOrbita(atual.camera);
  enviarCameraOrbita();
}

function sincronizarCameraDoEfeito() {
  if (typeof CameraOrbita === "undefined") return;
  atualizarDisponibilidadeDaCamera(CameraOrbita.temCamada3d(efeito));
  if (!orbitaCamera) return;
  cancelarArrasteCamera();
  resetarCamera();
}

async function aplicar(completo, opcoes, trocaDeEfeito) {
  var minha = geracao;
  if (completo) await carregarShaders();
  if (minha !== geracao) return false;
  var rc = Module.ccall("vfx_load_json", "number", ["string"], [serializar(efeito)]);
  if (!rc) reaplicarCameraOrbita(trocaDeEfeito);
  if (!rc && typeof atualizarPrevia === "function") atualizarPrevia();
  if (!rc && completo && typeof reinstalarPendentes === "function") reinstalarPendentes();
  if (rc) {
    mostrar(erroDoRuntime());
    return false;
  }
  if (completo) remontarPainel(opcoes);
  else efeitoDoPainel = efeito;
  atualizarMarcador();
  if (trocaDeEfeito) mostrar("");
  if (typeof exibirErroRuntime === "function") exibirErroRuntime(erroDoRuntime());
  else mostrar(completo ? erroDoRuntime() : "");
  return true;
}

async function restaurarPainel(minha, motivo, opcoes) {
  var restaurou = await aplicar(true, opcoes).catch(function () { return false; });
  if (minha !== geracao) return;
  if (!restaurou) remontarPainel(opcoes);
  mostrar(motivo);
}

function editar(mudanca) {
  return mudar(function () { fecharEdicaoViva(); mudanca(); }, true, true);
}

function editarSemRemontar(mudanca) {
  return mudar(function () { fecharEdicaoViva(); mudanca(); }, false, true);
}

function editarLeve(mudanca) {
  return mudar(function () { antesDaEdicaoViva(); mudanca(); }, false, false);
}

function aplicarTroca(trocaDeEfeito = true) {
  trocasEmVoo++;
  atualizarMarcador();
  return aplicar(true, undefined, trocaDeEfeito).finally(function () {
    trocasEmVoo--;
    atualizarMarcador();
  });
}

function prepararImportacao(minha) {
  var anterior = emAbertura || capturarEstadoDocumento();
  emAbertura = { ...anterior, minha: minha, importando: true };
  selecionada = -1;
}

async function irPara(texto, importando) {
  var abrindo = emAbertura;
  navegacao++;
  var minha = ++geracao;
  document.getElementById("efeitos").value = ARQUIVO;
  var atual = JSON.stringify(efeito);
  if (importando) prepararImportacao(minha);
  efeito = JSON.parse(texto);
  var ok = await aplicarTroca(!!importando).catch(function (e) { if (minha === geracao) mostrar(e.message); return false; });
  if (minha !== geracao) return false;
  if (importando) {
    if (!ok) await restaurarAbertura(emAbertura, true);
    return ok;
  }
  if (ok && abrindo) {
    ARQUIVO = abrindo.arquivo;
    salvo = abrindo.salvo;
    etagSalvo = abrindo.etagSalvo || null;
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

function tratarConflitoSalvar(alvo, novoArquivo) {
  if (novoArquivo) return mostrar("salvar vfx/" + alvo + ": já existe em disco; salve com outro nome");
  mostrar("salvar vfx/" + alvo + ": mudou em disco; reabra antes de salvar");
  if (typeof confirm === "function" && confirm("vfx/" + alvo + " mudou em disco. Reabrir a versão do disco?")) abrir(alvo);
}

async function salvar() {
  if (!efeito) return;
  if (salvarBloqueado()) return mostrar("salvar: aguarde a operação em andamento terminar");
  var texto = serializar(efeito), alvo = ARQUIVO, minha = geracao, doc = documento, novoArquivo = !salvo && !etagSalvo;
  salvandoEmVoo++;
  atualizarMarcador();
  try {
    var resp = await fetch("/vfx/" + alvo, { method: "PUT", headers: cabecalhosDeSalvar(), body: texto + "\n" });
    if (resp.status === 412) {
      if (minha === geracao && doc === documento && ARQUIVO === alvo) { gravacaoFalhou = true; tratarConflitoSalvar(alvo, novoArquivo); }
      return;
    }
    if (!resp.ok) throw new Error("HTTP " + resp.status);
    var novoEtag = lerEtag(resp);
    if (emAbertura && emAbertura.arquivo === alvo) { emAbertura.salvo = texto; emAbertura.etagSalvo = novoEtag; }
    if (minha !== geracao || doc !== documento || ARQUIVO !== alvo) return;
    salvo = texto; etagSalvo = novoEtag; gravacaoFalhou = false;
    await listarEfeitos();
  } catch (e) {
    if (minha === geracao && doc === documento && ARQUIVO === alvo) { gravacaoFalhou = true; mostrar("salvar vfx/" + alvo + ": " + e.message); }
  } finally {
    salvandoEmVoo--;
    atualizarMarcador();
  }
}

async function novo(preset) {
  if (naoSalvo() && !confirm("Descartar as alterações não salvas?")) return;
  var nome = prompt("Nome do novo efeito (minúsculas, números e _):");
  if (nome === null) return;
  navegacao++;
  var minha = ++geracao, antes = emAbertura || capturarEstadoDocumento();
  novosEmVoo++;
  atualizarMarcador();
  try {
    var nomes = await listarEfeitos();
    if (minha !== geracao) return;
    if (!NOME_VALIDO.test(nome) || nomes.indexOf(nome + ".json") >= 0) return mostrar("nome inválido (minúsculas, números e _) ou já existe: " + nome);
    emAbertura = null;
    gravacaoFalhou = false;
    ++documento;
    efeito = (typeof preset === "function" ? preset : novoEfeito)(nome);
    ARQUIVO = nome + ".json";
    salvo = "";
    etagSalvo = null;
    selecionada = -1;
    var ok = await aplicar(true, undefined, true).catch(function (e) { if (minha === geracao) mostrar(e.message); return false; });
    if (minha !== geracao) return;
    if (ok) { sincronizarCameraDoEfeito(); limparTira(); limparHistorico(); await listarEfeitos(); return; }
    await restaurarNovo(antes, minha);
  } finally {
    novosEmVoo--;
    atualizarMarcador();
  }
}

async function restaurarNovo(antes, minha) {
  var motivo = ultimoErro;
  restaurarEstadoDocumento(antes);
  await restaurarPainel(minha, motivo);
}

function montarImportar() {
  var seletor = document.getElementById("importar");
  if (Module.FS.analyzePath && !Module.FS.analyzePath("/sprites/demo/Prefabs").exists) {
    seletor.hidden = true;
    return;
  }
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

function lerRecurso(res) {
  return Module.FS.readFile("/sprites/demo/" + res.replace("res://", ""), { encoding: "utf8" });
}

function percorrerFs(fs, pasta, visitarArquivo, aceitarNome) {
  fs.readdir(pasta).forEach(function (nome) {
    if (!aceitarNome(nome)) return;
    var caminho = pasta + "/" + nome;
    if (fs.isDir(fs.stat(caminho).mode)) percorrerFs(fs, caminho, visitarArquivo, aceitarNome);
    else visitarArquivo(caminho, nome);
  });
}

function coletarImports(fs, pasta, out) {
  out = out || [];
  percorrerFs(fs, pasta, function (caminho, nome) {
    if (nome.endsWith(".import")) out.push(fs.readFile(caminho, { encoding: "utf8" }));
  }, function (nome) { return nome !== "." && nome !== ".."; });
  return out;
}

function leitorDeRecursos() {
  if (!lerRecurso.importados && Module.FS && Module.FS.stat && GodotImport.indexarImports) {
    lerRecurso.importados = GodotImport.indexarImports(coletarImports(Module.FS, "/sprites/demo"));
  }
  return lerRecurso;
}

function nomeDaImportacao(id, nomes) {
  if (nomes.indexOf(id + ".json") < 0) return id;
  var nome = prompt("Já existe vfx/" + id + ".json. Nome para reimportar (minúsculas, números e _):");
  if (nome === null) return null;
  if (NOME_VALIDO.test(nome) && nomes.indexOf(nome + ".json") < 0) return nome;
  mostrar("nome inválido (minúsculas, números e _) ou já existe: " + nome);
  return null;
}

async function importarGodot(caminho) {
  if (naoSalvo() && !confirm("Descartar as alterações não salvas?")) return;
  var id = caminho.split("/").pop().replace(/\.tscn$/, "").toLowerCase(), objeto;
  try {
    objeto = GodotImport.importarTscn(Module.FS.readFile(caminho, { encoding: "utf8" }), id, leitorDeRecursos());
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
  gravacaoFalhou = false;
  sincronizarCameraDoEfeito();
  limparTira();
  ++documento;
  ARQUIVO = nome + ".json";
  salvo = "";
  etagSalvo = null;
  limparHistorico();
  await listarEfeitos();
}

async function aoMudarEmDisco(nome) {
  var shader = /^shaders\/([^/]+)\.fs$/.exec(nome);
  if (shader) {
    invalidarShader(shader[1]);
    var falhou = null;
    await carregarShaders().catch(function (e) { falhou = e.message; });
    montarPainel();
    if (falhou || typeof exibirErroRuntime !== "function") return mostrar(falhou || erroDoRuntime());
    return exibirErroRuntime(erroDoRuntime());
  }
  if (typeof conferirComparacaoImpacto === "function") void conferirComparacaoImpacto(nome);
  if (nome !== ARQUIVO || salvandoEmVoo > 0) return;
  var nav = navegacao;
  try {
    var resp = await fetch("/vfx/" + nome, { cache: "no-store" });
    var texto = await resp.text();
    if (nav !== navegacao || nome !== ARQUIVO || salvandoEmVoo > 0) return;
    var disco = canonico(texto);
    if (disco === salvo) { etagSalvo = lerEtag(resp) || etagSalvo; return; }
    if (naoSalvo()) return mostrar("vfx/" + nome + " mudou em disco; suas alterações não salvas foram mantidas");
  } catch (e) {
    if (nav === navegacao && nome === ARQUIVO) mostrar("vfx/" + nome + ": " + e.message);
    return;
  }
  if (nav !== navegacao || nome !== ARQUIVO) return;
  await abrir(nome, true);
}

function baixarBytes(nome, dados, tipo) {
  var blob = new Blob([dados], { type: tipo });
  var url = URL.createObjectURL(blob);
  var a = document.createElement("a");
  a.href = url;
  a.download = nome;
  a.click();
  URL.revokeObjectURL(url);
}

function lerAssetRuntime(rel) {
  return Module.FS.readFile("/sprites/" + rel);
}

function exportarGodot() {
  if (!efeito) return;
  try {
    var pacote = GodotExportZip.empacotarGodot(efeito, lerAssetRuntime);
    baixarBytes(pacote.nome, pacote.bytes, "application/zip");
    mostrar("");
  } catch (e) {
    mostrar("Exportar Godot: " + e.message);
  }
}

function buscar(frame) { Module.ccall("vfx_seek", null, ["number"], [frame]); }

function pausar() {
  Module.ccall("vfx_pause", null, [], []);
  tocando = false;
}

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
    editar(function () {
      efeito.layers.push(camadaPadrao(tipo, folhas[0], shaders[0]));
      selecionada = efeito.layers.length - 1;
    });
  },
  selecionar: function (i) { selecionar(i, true); },
};
