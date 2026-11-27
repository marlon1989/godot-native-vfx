var GodotExportZip = (function () {
  var E = typeof module !== "undefined" ? require("./godot_export.js") : GodotExport;
  var TABELA_CRC = null;

  function tabelaCrc() {
    if (TABELA_CRC) return TABELA_CRC;
    var t = new Uint32Array(256);
    for (var i = 0; i < 256; i++) {
      var c = i;
      for (var k = 0; k < 8; k++) c = (c & 1) ? (0xedb88320 ^ (c >>> 1)) : (c >>> 1);
      t[i] = c >>> 0;
    }
    TABELA_CRC = t;
    return t;
  }

  function crc32(bytes) {
    var t = tabelaCrc(), c = 0xffffffff;
    for (var i = 0; i < bytes.length; i++) c = t[(c ^ bytes[i]) & 0xff] ^ (c >>> 8);
    return (c ^ 0xffffffff) >>> 0;
  }

  function utf8(texto) {
    return new TextEncoder().encode(String(texto));
  }

  function validarEntrada(ent, vistos) {
    var nome = ent && ent.nome ? String(ent.nome).replace(/\\/g, "/") : "";
    if (!nome || nome[0] === "/" || nome.indexOf("..") >= 0) {
      throw new Error("caminho inválido no zip: " + nome);
    }
    if (vistos[nome]) throw new Error("entrada duplicada no zip: " + nome);
    if (!(ent.dados instanceof Uint8Array)) throw new Error("dados inválidos no zip: " + nome);
    vistos[nome] = true;
    return { nomeBytes: utf8(nome), dados: ent.dados, crc: crc32(ent.dados) };
  }

  function cabecalhoLocal(it) {
    var b = new Uint8Array(30 + it.nomeBytes.length);
    var dv = new DataView(b.buffer);
    dv.setUint32(0, 0x04034b50, true);
    dv.setUint16(4, 20, true);
    dv.setUint16(6, 0x0800, true);
    dv.setUint32(14, it.crc, true);
    dv.setUint32(18, it.dados.length, true);
    dv.setUint32(22, it.dados.length, true);
    dv.setUint16(26, it.nomeBytes.length, true);
    b.set(it.nomeBytes, 30);
    return b;
  }

  function cabecalhoCentral(it, offset) {
    var b = new Uint8Array(46 + it.nomeBytes.length);
    var dv = new DataView(b.buffer);
    dv.setUint32(0, 0x02014b50, true);
    dv.setUint16(4, 20, true);
    dv.setUint16(6, 20, true);
    dv.setUint16(8, 0x0800, true);
    dv.setUint32(16, it.crc, true);
    dv.setUint32(20, it.dados.length, true);
    dv.setUint32(24, it.dados.length, true);
    dv.setUint16(28, it.nomeBytes.length, true);
    dv.setUint32(42, offset, true);
    b.set(it.nomeBytes, 46);
    return b;
  }

  function fimCentral(qtd, tamCd, offCd) {
    var b = new Uint8Array(22);
    var dv = new DataView(b.buffer);
    dv.setUint32(0, 0x06054b50, true);
    dv.setUint16(8, qtd, true);
    dv.setUint16(10, qtd, true);
    dv.setUint32(12, tamCd, true);
    dv.setUint32(16, offCd, true);
    return b;
  }

  function concatenar(partes) {
    var total = partes.reduce(function (s, p) { return s + p.length; }, 0);
    var out = new Uint8Array(total), pos = 0;
    partes.forEach(function (p) { out.set(p, pos); pos += p.length; });
    return out;
  }

  function criarZip(entradas) {
    if (!Array.isArray(entradas) || entradas.length === 0) throw new Error("zip sem entradas");
    var vistos = {}, locais = [], centrais = [], off = 0;
    var itens = entradas.map(function (e) { return validarEntrada(e, vistos); });
    itens.forEach(function (it) {
      var loc = cabecalhoLocal(it);
      centrais.push(cabecalhoCentral(it, off));
      locais.push(loc, it.dados);
      off += loc.length + it.dados.length;
    });
    var tamCd = centrais.reduce(function (s, c) { return s + c.length; }, 0);
    return concatenar(locais.concat(centrais, [fimCentral(itens.length, tamCd, off)]));
  }

  function prepararGodot(efeito, lerBytes, opcoes) {
    if (typeof lerBytes !== "function") throw new Error("leitor de assets obrigatório para gerar zip");
    var res = E.exportarComAssets(efeito, opcoes);
    var nomeCena = (efeito.id || "efeito") + ".tscn";
    var entradas = [{ nome: nomeCena, dados: utf8(res.tscn) }];
    res.assets.forEach(function (a) {
      var bytes = lerBytes(a.origem);
      if (!(bytes instanceof Uint8Array) || bytes.length === 0) {
        throw new Error("asset ausente ou vazio para o zip: " + a.origem);
      }
      entradas.push({ nome: a.destino, dados: bytes });
    });
    return { nome: (efeito.id || "efeito") + ".zip", entradas: entradas, assets: res.assets };
  }

  function empacotarGodot(efeito, lerBytes, opcoes) {
    var pacote = prepararGodot(efeito, lerBytes, opcoes);
    return { nome: pacote.nome, bytes: criarZip(pacote.entradas), assets: pacote.assets };
  }

  return { crc32: crc32, criarZip: criarZip, prepararGodot: prepararGodot, empacotarGodot: empacotarGodot };
})();

if (typeof module !== "undefined") module.exports = GodotExportZip;
