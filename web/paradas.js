// Lista de paradas [t, valor] de uma curva ou de um gradiente, com os limites do parser C:
// de 1 a 16 paradas, t estritamente crescente em [0, 1]. Funções puras: devolvem uma lista nova.
var Paradas = (function () {
  var MAX = 16, EPS = 0.001;

  function arredondar(t) { return Math.round(t * 1000) / 1000; } // 3 casas: diff limpo no git

  function adicionar(p, t, v) {
    t = Math.min(Math.max(arredondar(t), 0), 1);
    if (p.length >= MAX || p.some(function (x) { return x[0] === t; })) return p;
    return p.concat([[t, v]]).sort(function (a, b) { return a[0] - b[0]; });
  }

  // O t da parada i fica entre as vizinhas; sem espaço entre elas, o t não muda.
  function mover(p, i, t, v) {
    var a = i > 0 ? p[i - 1][0] + EPS : 0;
    var b = i < p.length - 1 ? p[i + 1][0] - EPS : 1;
    var q = p.slice();
    q[i] = [b - a < 1e-9 ? p[i][0] : Math.max(a, Math.min(arredondar(t), b)), v];
    return q;
  }

  function remover(p, i) {
    return p.length > 1 ? p.filter(function (_, k) { return k !== i; }) : p;
  }

  // [valor da esquerda, valor da direita, fração entre eles] em t; fora das pontas o valor é fixo.
  // Mesma regra de stops_at em src/vfx_json.c.
  function segmento(p, t) {
    if (t <= p[0][0]) return [p[0][1], p[0][1], 0];
    for (var i = 1; i < p.length; i++) {
      if (t <= p[i][0]) return [p[i - 1][1], p[i][1], (t - p[i - 1][0]) / (p[i][0] - p[i - 1][0])];
    }
    var ultimo = p[p.length - 1][1];
    return [ultimo, ultimo, 0];
  }

  return { adicionar: adicionar, mover: mover, remover: remover, segmento: segmento };
})();

if (typeof module !== "undefined") module.exports = Paradas;
