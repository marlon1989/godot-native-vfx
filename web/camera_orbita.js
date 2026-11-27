var CameraOrbita = (function () {
  var PADRAO = { position: [0, 2, 6], target: [0, -0.5, 0], fov: 50 };
  var MAX_PITCH = 89 * Math.PI / 180;
  var SENS_ORBITA = 0.008;
  var DIST_MIN = 0.2;
  var DIST_MAX = 200;

  function clamp(x, min, max) { return Math.max(min, Math.min(max, x)); }

  function criarOrbita(cam) {
    cam = cam || PADRAO;
    var position = cam.position || PADRAO.position;
    var target = cam.target || PADRAO.target;
    var offset = position.map(function (x, i) { return x - target[i]; });
    var dist = Math.hypot(...offset);
    if (dist < 1e-6) {
      offset = [0, 2.5, 6];
      dist = Math.hypot(...offset);
    }
    return {
      target: target.slice(), fov: cam.fov === undefined ? PADRAO.fov : cam.fov, dist: dist,
      yaw: Math.atan2(offset[0], offset[2]),
      pitch: clamp(Math.asin(clamp(offset[1] / dist, -1, 1)), -MAX_PITCH, MAX_PITCH),
    };
  }

  function posicaoDaOrbita(s) {
    var horizontal = s.dist * Math.cos(s.pitch);
    return [s.target[0] + horizontal * Math.sin(s.yaw),
      s.target[1] + s.dist * Math.sin(s.pitch), s.target[2] + horizontal * Math.cos(s.yaw)];
  }

  function orbitar(s, dx, dy) {
    if (![dx, dy].every(Number.isFinite)) return { ...s };
    return { ...s, yaw: s.yaw - dx * SENS_ORBITA, pitch: clamp(s.pitch + dy * SENS_ORBITA, -MAX_PITCH, MAX_PITCH) };
  }

  function panOrbita(s, dx, dy, alturaPx) {
    if (![dx, dy, alturaPx].every(Number.isFinite)) return { ...s };
    var cy = Math.cos(s.yaw), sy = Math.sin(s.yaw), sp = Math.sin(s.pitch);
    var right = [cy, 0, -sy], up = [-sp * sy, Math.cos(s.pitch), -sp * cy];
    var escala = 2 * s.dist * Math.tan(s.fov * Math.PI / 360) / Math.max(alturaPx || 360, 1);
    var target = s.target.map(function (x, i) { return x + (-dx * right[i] + dy * up[i]) * escala; });
    return { ...s, target: target };
  }

  function zoomOrbita(s, deltaY, deltaMode) {
    if (![deltaY, deltaMode].every(Number.isFinite)) return { ...s };
    var unidade = deltaMode === 1 ? 16 : deltaMode === 2 ? 400 : 1;
    var delta = clamp(deltaY * unidade, -300, 300);
    var dist = clamp(s.dist * Math.exp(delta * 0.0015), Math.min(DIST_MIN, s.dist), Math.max(DIST_MAX, s.dist));
    return { ...s, dist: dist };
  }

  function focarOrigem(s, alvo) {
    var destino = alvo === undefined || alvo === null ? [0, 0, 0] : alvo;
    if (!Array.isArray(destino) || destino.length < 3 || !destino.slice(0, 3).every(Number.isFinite)) return { ...s };
    var pos = posicaoDaOrbita(s);
    var offset = [pos[0] - destino[0], pos[1] - destino[1], pos[2] - destino[2]];
    var dist = Math.hypot(...offset);
    if (dist < 1e-6) {
      offset = [0, 2.5, 6];
      dist = Math.hypot(...offset);
    }
    return { ...s, target: destino.slice(0, 3), dist: dist,
      yaw: Math.atan2(offset[0], offset[2]), pitch: Math.atan2(offset[1], Math.hypot(offset[0], offset[2])) };
  }

  function ehCamada3d(c) {
    return !!(c && (c.type === "particles3d" || c.type === "trail3d"));
  }

  function temCamada3d(ef) {
    return !!(ef && Array.isArray(ef.layers) && ef.layers.some(ehCamada3d));
  }

  function camadaAtiva3d(c, q) {
    if (!ehCamada3d(c)) return false;
    var start = Number.isFinite(c.start) ? c.start : 0;
    if (!(q >= start && (c.end === undefined || c.end === null || q < c.end))) return false;
    if (c.type === "particles3d" && c.one_shot && Number.isFinite(c.life) && c.life > 0) {
      return q <= start + c.life * (c.explosiveness === 1 ? 1 : 2 - (c.explosiveness || 0));
    }
    return true;
  }

  function vetorFinito(valores, inicio) {
    if (!Array.isArray(valores) || valores.length < inicio + 3) return [0, 0, 0];
    var vetor = [valores[inicio], valores[inicio + 1], valores[inicio + 2]];
    return vetor.every(Number.isFinite) ? vetor : [0, 0, 0];
  }

  function origemDaCamada3d(c, vel, q) {
    var pos = vetorFinito(c.transform, 9);
    if (c.follow === false) return pos;
    return pos.map(function (x, i) { return x + vel[i] * (q / 60); });
  }

  function centroDoEfeito3d(ef, frame) {
    if (!ef || !Array.isArray(ef.layers)) return [0, 0, 0];
    var q = Number.isFinite(frame) && frame >= 0 ? frame : 0;
    var vel = vetorFinito(ef.motion && ef.motion.velocity, 0);
    var camadas = ef.layers.filter(ehCamada3d);
    if (!camadas.length) return [0, 0, 0];
    var ativas = camadas.filter(function (c) { return camadaAtiva3d(c, q); });
    var selecionadas = ativas.length ? ativas : camadas;
    var soma = [0, 0, 0];
    for (var c of selecionadas) {
      var pos = ativas.length ? origemDaCamada3d(c, vel, q) : vetorFinito(c.transform, 9);
      soma[0] += pos[0];
      soma[1] += pos[1];
      soma[2] += pos[2];
    }
    return soma.map(function (x) { return x / selecionadas.length; });
  }

  return { criarOrbita: criarOrbita, posicaoDaOrbita: posicaoDaOrbita, orbitar: orbitar,
    panOrbita: panOrbita, zoomOrbita: zoomOrbita, focarOrigem: focarOrigem, temCamada3d: temCamada3d,
    centroDoEfeito3d: centroDoEfeito3d };
})();

if (typeof module !== "undefined") module.exports = CameraOrbita;
