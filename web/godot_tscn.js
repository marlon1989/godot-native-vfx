// Fase 6A/6D: parser do texto de cena (.tscn) e de recurso (.tres) do Godot 4.4. Funções puras: sem DOM e sem fs.
// Usado por godot_import.js; as regras de importação estão lá.
var GodotTscn = (function () {
  var ESCAPES = { n: "\n", t: "\t" };

  // Saldo de ( [ { fora de strings; uma string aberta conta como nível (code = "..." tem quebras de linha).
  function saldo(s) {
    var d = 0, str = false;
    for (var i = 0; i < s.length; i++) {
      var c = s[i];
      if (str) { if (c === "\\") i++; else if (c === '"') str = false; }
      else if (c === '"') str = true;
      else if (c === "(" || c === "[" || c === "{") d++;
      else if (c === ")" || c === "]" || c === "}") d--;
    }
    return str ? d + 1 : d;
  }

  // Seções: {cab: texto entre colchetes, linhas: ["chave = valor", ...]}. Valores multilinha são juntados.
  function secoes(texto) {
    var out = [], atual = null, pend = null;
    texto.split("\n").forEach(function (bruta) {
      var t = bruta.trim();
      if (pend !== null) {
        pend += "\n" + bruta; // linha crua: dentro de code = "..." a indentação é conteúdo
        if (saldo(pend) <= 0) { atual.linhas.push(pend); pend = null; }
      } else if (t === "") {
        return;
      } else if (t[0] === "[" && saldo(t) === 0) {
        atual = { cab: t.slice(1, -1), linhas: [] };
        out.push(atual);
      } else if (saldo(t) > 0) {
        pend = t;
      } else {
        atual.linhas.push(t);
      }
    });
    return out;
  }

  // Atributos do cabeçalho: name="X", type="Y", parent=".", id=ID, node_paths=PackedStringArray("a").
  function atributos(cab) {
    var out = {}, re = /(\w+)=("(?:[^"\\]|\\.)*"|[^\s"(]+(?:\([^)]*\))?)/g, m;
    while ((m = re.exec(cab))) {
      out[m[1]] = m[2][0] === '"' ? m[2].slice(1, -1) : m[2];
    }
    return out;
  }

  function lerValor(s) { return valorEm({ s: s, i: 0 }); }

  function pular(p) { while (p.i < p.s.length && /\s/.test(p.s[p.i])) p.i++; }

  function valorEm(p) {
    pular(p);
    var c = p.s[p.i];
    if (c === '"') return texto(p);
    if (c === "&") { p.i++; return texto(p); } // StringName
    if (c === "[") return itens(p, "]");
    if (c === "{") return dicionario(p);
    if (c !== undefined && /[-+.\d]/.test(c)) return numero(p);
    return identificador(p);
  }

  function texto(p) {
    if (p.s[p.i] !== '"') throw new Error("string esperada na posição " + p.i);
    var out = "";
    for (p.i++; p.i < p.s.length && p.s[p.i] !== '"'; p.i++) {
      if (p.s[p.i] === "\\") { p.i++; out += ESCAPES[p.s[p.i]] || p.s[p.i]; }
      else out += p.s[p.i];
    }
    if (p.i >= p.s.length) throw new Error("string sem fechamento");
    p.i++;
    return out;
  }

  function numero(p) {
    var m = /^[-+]?(\d+\.?\d*|\.\d+)([eE][-+]?\d+)?/.exec(p.s.slice(p.i));
    if (!m) throw new Error("número inválido na posição " + p.i);
    p.i += m[0].length;
    return Number(m[0]);
  }

  // true, false, null ou Nome(args): SubResource("id"), ExtResource("id"), Vector2(...), Transform3D(...)...
  function identificador(p) {
    var m = /^[A-Za-z_]\w*/.exec(p.s.slice(p.i));
    if (!m) throw new Error("valor inesperado na posição " + p.i + ": " + p.s.slice(p.i, p.i + 20));
    p.i += m[0].length;
    var nome = m[0];
    if (nome === "true") return true;
    if (nome === "false") return false;
    if (nome === "null") return null;
    if (p.s[p.i] !== "(") throw new Error("identificador inesperado: " + nome);
    return construir(nome, itens(p, ")"));
  }

  function construir(nome, args) {
    if (nome === "SubResource") return { ref: "sub", id: args[0] };
    if (nome === "ExtResource") return { ref: "ext", id: args[0] };
    if (nome === "NodePath") return args[0];
    return args;
  }

  // Itens até o fechamento; "chave: valor" vira {chave, valor} (dicionários e Object(...)).
  function itens(p, fim) {
    var out = [];
    p.i++;
    for (;;) {
      pular(p);
      var c = p.s[p.i];
      if (c === undefined) throw new Error("fechamento " + fim + " ausente");
      if (c === fim) { p.i++; return out; }
      if (c === ",") { p.i++; continue; }
      var v = valorEm(p);
      pular(p);
      if (p.s[p.i] === ":") { p.i++; out.push({ chave: v, valor: valorEm(p) }); }
      else out.push(v);
    }
  }

  function dicionario(p) {
    var o = {};
    itens(p, "}").forEach(function (it) { o[it.chave] = it.valor; });
    return o;
  }

  function propriedades(sec) {
    var o = {};
    sec.linhas.forEach(function (st) {
      var k = st.indexOf("=");
      o[st.slice(0, k).trim()] = lerValor(st.slice(k + 1));
    });
    return o;
  }

  // Caminho do nó na cena: "." para a raiz; "Pai/Filho" para os demais (como o atributo parent).
  function caminhoDoNo(no) {
    if (no.pai === undefined) return ".";
    return no.pai === "." ? no.nome : no.pai + "/" + no.nome;
  }

  // Índice de um .tscn (nodes, subs, exts, porCaminho) ou de um .tres (recurso: as propriedades de [resource]).
  function indexar(texto) {
    var r = { nos: [], subs: {}, exts: {}, porCaminho: {}, recurso: null };
    secoes(texto).forEach(function (sec) {
      var tipo = sec.cab.split(" ")[0], at = atributos(sec.cab);
      if (tipo === "node") {
        var no = { nome: at.name, tipo: at.type, pai: at.parent, props: propriedades(sec) };
        if (at.instance) no.instancia = lerValor(at.instance);
        r.nos.push(no);
        r.porCaminho[caminhoDoNo(no)] = no;
      } else if (tipo === "sub_resource") {
        r.subs[at.id] = { tipo: at.type, props: propriedades(sec) };
      } else if (tipo === "ext_resource") {
        r.exts[at.id] = { tipo: at.type, path: at.path };
      } else if (tipo === "resource") {
        r.recurso = propriedades(sec);
      }
    });
    return r;
  }

  return { indexar: indexar };
})();

if (typeof module !== "undefined") module.exports = GodotTscn;
