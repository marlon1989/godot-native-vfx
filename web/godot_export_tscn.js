var GodotExportTscn = (function () {
  function num(v) {
    if (typeof v !== "number" || !Number.isFinite(v)) {
      throw new Error("número inválido na exportação: " + v);
    }
    var limpo = Number(v.toPrecision(12)) + 0;
    return String(limpo);
  }

  function flut(v) {
    var s = num(v);
    return s.indexOf(".") < 0 && s.indexOf("e") < 0 && s.indexOf("E") < 0 ? s + ".0" : s;
  }

  function inteiro(v) {
    if (typeof v !== "number" || !Number.isFinite(v)) {
      throw new Error("inteiro inválido na exportação: " + v);
    }
    return String(Math.round(v) + 0);
  }

  function texto(s) {
    var esc = String(s).replace(/\\/g, "\\\\").replace(/"/g, '\\"').replace(/\n/g, "\\n");
    return '"' + esc + '"';
  }

  function vec2(v) {
    return "Vector2(" + num(v[0]) + ", " + num(v[1]) + ")";
  }

  function vec3(v) {
    return "Vector3(" + num(v[0]) + ", " + num(v[1]) + ", " + num(v[2]) + ")";
  }

  function cor(c) {
    var a = c.length > 3 ? c[3] : 1;
    return "Color(" + num(c[0]) + ", " + num(c[1]) + ", " + num(c[2]) + ", " + num(a) + ")";
  }

  function transform(t) {
    if (!Array.isArray(t) || t.length !== 12) {
      throw new Error("transform deve ter 12 números");
    }
    return "Transform3D(" + t.map(num).join(", ") + ")";
  }

  function packedFloat(arr) {
    return "PackedFloat32Array(" + arr.map(num).join(", ") + ")";
  }

  function packedColor(arr) {
    return "PackedColorArray(" + arr.map(num).join(", ") + ")";
  }

  function hexParaRgba(h) {
    if (Array.isArray(h)) {
      return [h[0], h[1], h[2], h.length > 3 ? h[3] : 1];
    }
    var m = /^#([0-9a-fA-F]{6}|[0-9a-fA-F]{8})$/.exec(String(h));
    if (!m) throw new Error("cor hex inválida: " + h);
    var s = m[1];
    var r = parseInt(s.slice(0, 2), 16) / 255;
    var g = parseInt(s.slice(2, 4), 16) / 255;
    var b = parseInt(s.slice(4, 6), 16) / 255;
    var a = s.length === 8 ? parseInt(s.slice(6, 8), 16) / 255 : 1;
    return [r, g, b, a];
  }

  function gradienteSub(doc, paradas) {
    var offsets = [], cores = [];
    paradas.forEach(function (p) {
      offsets.push(p[0]);
      var rgba = hexParaRgba(p[1]);
      cores.push(rgba[0], rgba[1], rgba[2], rgba[3]);
    });
    return doc.sub("Gradient", [
      "offsets = " + packedFloat(offsets),
      "colors = " + packedColor(cores),
    ]);
  }

  function gradienteTextura1dSub(doc, paradas, hdr) {
    if (!Array.isArray(paradas) || paradas.length === 0) throw new Error("color_ramp vazio na exportação");
    var linhas = ["gradient = " + gradienteSub(doc, paradas)];
    if (hdr && paradas.some(function (p) { return Array.isArray(p[1]); })) linhas.push("use_hdr = true");
    return doc.sub("GradientTexture1D", linhas);
  }

  function blocoExt(e) {
    return '[ext_resource type="' + e.tipo + '" path=' + texto(e.path) + ' id="' + e.id + '"]';
  }

  function blocoSub(s) {
    var cab = '[sub_resource type="' + s.tipo + '" id="' + s.id + '"]';
    return s.linhas.length ? cab + "\n" + s.linhas.join("\n") : cab;
  }

  function blocoNo(n) {
    var cab = "[node name=" + texto(n.nome) + ' type="' + n.tipo + '"';
    if (n.pai !== undefined) cab += " parent=" + texto(n.pai);
    cab += "]";
    return n.linhas.length ? cab + "\n" + n.linhas.join("\n") : cab;
  }

  function particulas3d(camada, seedRaiz, linhas, refs) {
    var semente = camada.seed !== undefined ? camada.seed : seedRaiz;
    if (semente !== undefined) {
      linhas.push("seed = " + inteiro(semente));
      linhas.push("use_fixed_seed = true");
    }
    linhas.push("process_material = " + refs.processo);
    linhas.push("draw_pass_1 = " + refs.malha);
    this.no(camada.name, "GPUParticles3D", camada.pai || ".", linhas);
  }

  function criarDoc() {
    var exts = [], extPorChave = {}, subs = [], nos = [], seqExt = 0, seqSub = 0;
    return {
      ext: function (tipo, path) {
        var chave = tipo + ":" + path;
        if (!extPorChave[chave]) {
          var id = (++seqExt) + "_" + tipo.toLowerCase();
          extPorChave[chave] = id;
          exts.push({ tipo: tipo, path: path, id: id });
        }
        return 'ExtResource("' + extPorChave[chave] + '")';
      },
      sub: function (tipo, linhas) {
        var id = tipo + "_" + (++seqSub);
        subs.push({ tipo: tipo, id: id, linhas: linhas });
        return 'SubResource("' + id + '")';
      },
      no: function (nome, tipo, pai, linhas) {
        nos.push({ nome: nome, tipo: tipo, pai: pai, linhas: linhas });
      },
      particulas3d: particulas3d,
      serializar: function () {
        var passos = exts.length + subs.length + 1;
        var blocos = ["[gd_scene load_steps=" + passos + " format=3]"];
        if (exts.length) blocos.push(exts.map(blocoExt).join("\n"));
        return blocos.concat(subs.map(blocoSub), nos.map(blocoNo)).join("\n\n") + "\n";
      },
    };
  }

  function destinoAsset(rel) {
    var limpo = String(rel).replace(/^\/+/, "");
    return limpo.indexOf("demo/") === 0 ? limpo.slice(5) : limpo;
  }

  function caminhoRes(rel, opcoes) {
    var pre = (opcoes && opcoes.prefixoRes) || "res://";
    var dest = destinoAsset(rel);
    if (opcoes && opcoes.coletar && !opcoes.coletar.vistos[dest]) {
      opcoes.coletar.vistos[dest] = true;
      opcoes.coletar.lista.push({ origem: String(rel).replace(/^\/+/, ""), destino: dest });
    }
    return pre + dest;
  }

  function curvaSub(doc, pontos) {
    if (!Array.isArray(pontos) || pontos.length === 0) {
      throw new Error("curva vazia na exportação");
    }
    var minY = Infinity, maxY = -Infinity, dados = [], n = pontos.length;
    for (var i = 0; i < n; i++) {
      var x = pontos[i][0], y = pontos[i][1];
      if (y < minY) minY = y;
      if (y > maxY) maxY = y;
      var esq = i > 0 ? (y - pontos[i - 1][1]) / (x - pontos[i - 1][0]) : 0;
      var dir = i < n - 1 ? (pontos[i + 1][1] - y) / (pontos[i + 1][0] - x) : 0;
      dados.push(vec2([x, y]) + ", " + flut(esq) + ", " + flut(dir) + ", 1, 1");
    }
    var linhas = [];
    if (minY < 0 || maxY > 1) {
      linhas.push("_limits = [" + flut(Math.min(0, minY)) + ", " + flut(Math.max(1, maxY)) + ", 0.0, 1.0]");
    }
    linhas.push("_data = [" + dados.join(", ") + "]");
    linhas.push("point_count = " + n);
    return doc.sub("Curve", linhas);
  }

  return {
    num: num,
    flut: flut,
    inteiro: inteiro,
    texto: texto,
    vec2: vec2,
    vec3: vec3,
    cor: cor,
    transform: transform,
    packedFloat: packedFloat,
    packedColor: packedColor,
    hexParaRgba: hexParaRgba,
    gradienteSub: gradienteSub,
    gradienteTextura1dSub: gradienteTextura1dSub,
    caminhoRes: caminhoRes,
    curvaSub: curvaSub,
    criarDoc: criarDoc,
  };
})();

if (typeof module !== "undefined") module.exports = GodotExportTscn;
