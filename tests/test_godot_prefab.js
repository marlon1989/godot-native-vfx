const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const { importarTscn } = require("../web/godot_import.js");
const { serializar, canonico } = require("../web/efeito.js");

const DEMO = path.join(__dirname, "..", "sprites", "demo");
const ler = (rel) => fs.readFileSync(path.join(DEMO, rel), "utf8");
const lerRes = (res) => ler(res.replace("res://", ""));
const efeito = (rel, id) => importarTscn(ler(rel), id || "teste", lerRes);
const camada = (e, nome) => {
  const c = e.layers.find((l) => l.name === nome);
  assert.ok(c, "camada " + nome + " existe");
  return c;
};

const CENA = (...blocos) => "[gd_scene load_steps=2 format=3]\n\n" + blocos.join("");
const NO = (nome, tipo, pai, linhas) =>
  '[node name="' + nome + '" type="' + tipo + '"' + (pai === undefined ? "" : ' parent="' + pai + '"') +
  "]\n" + (linhas || []).join("\n") + "\n\n";
const EXT = (tipo, id, caminho) => '[ext_resource type="' + tipo + '" path="' + caminho + '" id="' + id + '"]\n\n';
const RAIZ = NO("Raiz", "Node3D", undefined, []);
const PROJETIL = (opcoes) => {
  const o = opcoes || {};
  const linhas = ['script = ExtResource("s")', "speed = " + (o.speed === undefined ? "14.0" : o.speed)];
  const blocos = [EXT("Script", "s", "res://Scripts/ProjectileMove.gd")];
  if (o.muzzle) { blocos.push(EXT("PackedScene", "m", o.muzzle)); linhas.push('muzzle_prefab = ExtResource("m")'); }
  if (o.impact) { blocos.push(EXT("PackedScene", "i", o.impact)); linhas.push('impact_prefab = ExtResource("i")'); }
  blocos.push(NO("P", "RigidBody3D", undefined, linhas), NO("Faisca", "GPUParticles3D", ".", ["lifetime = 0.5"]));
  return CENA(...blocos);
};
const PREFAB = (...nos) => CENA(RAIZ, ...nos);
const SIMPLES = PREFAB(NO("Brilho", "GPUParticles3D", ".", ["lifetime = 0.2"]));
const mapa = (arquivos) => (res) => {
  if (!(res in arquivos)) throw new Error("não existe: " + res);
  return arquivos[res];
};
const erroDe = (fn) => {
  try { fn(); } catch (e) { return e.message; }
  assert.fail("esperava erro");
};

test("T-04 Projectile01 real: impacto parado virado para a normal, muzzle com o projétil, fim em 90", () => {
  const e = efeito("Prefabs/vfx_Projectile01.tscn", "p1");
  assert.deepEqual(e.motion, { velocity: [0, 0, -14] });
  assert.equal(camada(e, "CapsuleBright").end, 90, "projétil some no contato");
  assert.equal(camada(e, "TrailDark").end, 90, "rastro também");
  const impacto = camada(e, "Impact/ImpactParticlesBright");
  assert.equal(impacto.start, 90, "impacto nasce em start + T");
  assert.equal(impacto.follow, false);
  assert.equal(impacto.end, undefined, "impacto não tem fim");
  assert.deepEqual(impacto.transform, [1, 0, 8.74228e-8, 0, 1, 0, -8.74228e-8, 0, 1, 0, 0, -21.194093]);
  const muzzle = camada(e, "Muzzle/QuickImpact");
  assert.equal(muzzle.start, 0, "muzzle começa com o projétil");
  assert.equal(muzzle.follow, true);
  assert.deepEqual(muzzle.transform, [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0]);
  assert.equal(e.duration, 300);
});

test("T-04 Projectile01 real: 23 camadas, na ordem projétil, muzzle, impacto; prefixos Muzzle/ e Impact/", () => {
  const e = efeito("Prefabs/vfx_Projectile01.tscn", "p1");
  assert.equal(e.layers.length, 23, "9 do projétil + 6 do muzzle + 8 do impacto");
  const nomes = e.layers.map((l) => l.name);
  assert.equal(nomes.indexOf("Muzzle/QuickImpact"), 9);
  assert.equal(nomes.indexOf("Impact/Fire"), 22, "último do impacto: 9 + 6 + 8 - 1");
  assert.ok(nomes.slice(0, 9).every((n) => !/^(Muzzle|Impact)\//.test(n)), "projétil sem prefixo");
});

test("T-04 Projectile02 real: 9 + 6 + 9 = 24 camadas", () => {
  const e = efeito("Prefabs/vfx_Projectile02.tscn", "p2");
  assert.equal(e.layers.length, 24);
  assert.equal(e.layers.filter((l) => l.name.indexOf("Muzzle/") === 0).length, 6);
  assert.equal(e.layers.filter((l) => l.name.indexOf("Impact/") === 0).length, 9);
});

test("T-01 muzzle_prefab ausente (ler lança): erro cita res:// e a propriedade", () => {
  const msg = erroDe(() => importarTscn(PROJETIL({ muzzle: "res://Prefabs/Nao.tscn" }), "p", () => { throw new Error("ENOENT"); }));
  assert.match(msg, /muzzle_prefab/);
  assert.match(msg, /res:\/\/Prefabs\/Nao\.tscn/);
});

test("T-01 impact_prefab ilegível (ler devolve vazio ou undefined): erro cita res:// e a propriedade", () => {
  for (const vazio of [undefined, ""]) {
    const msg = erroDe(() => importarTscn(PROJETIL({ impact: "res://Prefabs/X.tscn" }), "p", () => vazio));
    assert.match(msg, /impact_prefab/);
    assert.match(msg, /res:\/\/Prefabs\/X\.tscn/);
  }
});

test("T-01 prefab declarado sem leitor (sem ler): erro, nunca cai no projétil sozinho", () => {
  const msg = erroDe(() => importarTscn(PROJETIL({ muzzle: "res://Prefabs/X.tscn" }), "p"));
  assert.match(msg, /muzzle_prefab/);
});

test("T-01 prefab lido sem camadas: erro cita res:// e a propriedade", () => {
  const vazio = PREFAB();
  const msg = erroDe(() => importarTscn(PROJETIL({ muzzle: "res://a.tscn" }), "p", mapa({ "res://a.tscn": vazio })));
  assert.match(msg, /muzzle_prefab/);
  assert.match(msg, /res:\/\/a\.tscn/);
  assert.match(msg, /sem camadas/);
});

test("T-01 propriedade ausente no .tscn não é erro: projétil sem prefab", () => {
  const e = importarTscn(PROJETIL({}), "p", mapa({}));
  assert.equal(e.layers.length, 1);
  assert.equal(e.layers[0].name, "Faisca");
  assert.equal(e.layers[0].end, 90);
});

test("T-02 auto-referência (muzzle aponta para si mesmo): erro com a cadeia, sem estouro", () => {
  const a = PROJETIL({ muzzle: "res://a.tscn" });
  const msg = erroDe(() => importarTscn(a, "p", mapa({ "res://a.tscn": a })));
  assert.match(msg, /ciclo/);
  assert.match(msg, /res:\/\/a\.tscn → res:\/\/a\.tscn/);
});

test("T-02 ciclo indireto A -> B -> A: erro com a cadeia completa", () => {
  const a = PROJETIL({ muzzle: "res://b.tscn" });
  const b = PROJETIL({ impact: "res://a.tscn" });
  const msg = erroDe(() => importarTscn(PROJETIL({ muzzle: "res://a.tscn" }), "p",
    mapa({ "res://a.tscn": a, "res://b.tscn": b })));
  assert.match(msg, /ciclo/);
  assert.match(msg, /res:\/\/a\.tscn → res:\/\/b\.tscn → res:\/\/a\.tscn/);
});

test("T-02 profundidade: 4 prefabs aninhados passam; o quinto dá erro de limite", () => {
  const arquivos = {
    "res://p1.tscn": PROJETIL({ muzzle: "res://p2.tscn" }),
    "res://p2.tscn": PROJETIL({ muzzle: "res://p3.tscn" }),
    "res://p3.tscn": PROJETIL({ muzzle: "res://p4.tscn" }),
    "res://p4.tscn": SIMPLES,
    "res://p5.tscn": SIMPLES,
  };
  assert.ok(importarTscn(PROJETIL({ muzzle: "res://p1.tscn" }), "p", mapa(arquivos)));
  arquivos["res://p4.tscn"] = PROJETIL({ muzzle: "res://p5.tscn" });
  const msg = erroDe(() => importarTscn(PROJETIL({ muzzle: "res://p1.tscn" }), "p", mapa(arquivos)));
  assert.match(msg, /limite/);
});

test("T-03 colisão de nome dentro do mesmo prefab: erro, sem renomear", () => {
  const dup = PREFAB(
    NO("Grupo1", "Node3D", ".", []), NO("X", "GPUParticles3D", "Grupo1", []),
    NO("Grupo2", "Node3D", ".", []), NO("X", "GPUParticles3D", "Grupo2", []));
  const msg = erroDe(() => importarTscn(PROJETIL({ muzzle: "res://d.tscn" }), "p", mapa({ "res://d.tscn": dup })));
  assert.match(msg, /repetid/);
  assert.match(msg, /Muzzle\/X/);
});

test("T-03 nomes únicos: caso feliz, e o mesmo nome em muzzle e impacto não colide (prefixos diferentes)", () => {
  const pre = PREFAB(NO("X", "GPUParticles3D", ".", []));
  const e = importarTscn(PROJETIL({ muzzle: "res://m.tscn", impact: "res://i.tscn" }), "p", mapa({ "res://m.tscn": pre, "res://i.tscn": pre }));
  assert.ok(camada(e, "Muzzle/X"));
  assert.ok(camada(e, "Impact/X"));
  assert.equal(new Set(e.layers.map((l) => l.name)).size, e.layers.length);
});

test("T-06 speed 0 ou não finito: erro no importador, nunca null no JSON", () => {
  assert.match(erroDe(() => importarTscn(PROJETIL({ speed: "0.0" }), "p", mapa({}))), /speed/);
  assert.match(erroDe(() => importarTscn(PROJETIL({ speed: "1e400" }), "p", mapa({}))), /speed/);
});

test("T-06 derivado não finito (speed 1e308 · 90 / 60 dá infinito): erro, sem null no texto", () => {
  const pre = PREFAB(NO("X", "GPUParticles3D", ".", []));
  const msg = erroDe(() => importarTscn(PROJETIL({ speed: "1e308", impact: "res://i.tscn" }), "p", mapa({ "res://i.tscn": pre })));
  assert.match(msg, /finito/);
  const real = efeito("Prefabs/vfx_Projectile01.tscn", "p1");
  assert.equal(real.motion.velocity.length, 3);
  assert.ok(real.motion.velocity.every(Number.isFinite));
  assert.ok(real.layers.length > 0);
  real.layers.forEach((c) => {
    assert.equal(c.transform.length, 12, c.name);
    assert.ok(c.transform.every(Number.isFinite), c.name);
  });
});

const INST = (nome, linhas) =>
  '[node name="' + nome + '" parent="." instance=ExtResource("p")]\n' + (linhas || []).join("\n") + "\n\n";
const CENA_INST = (...nos) => CENA(EXT("PackedScene", "p", "res://pre.tscn"), RAIZ, ...nos);
const UM = PREFAB(NO("Brilho", "GPUParticles3D", ".", ["transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0)"]));

test("I1 instance=: camadas do prefab com prefixo do nó e transform composto com o da instância", () => {
  const e = importarTscn(CENA_INST(INST("A", ["transform = Transform3D(0, 0, 1, 0, 1, 0, -1, 0, 0, 10, 0, 0)"])),
    "c", mapa({ "res://pre.tscn": UM }));
  assert.deepEqual(e.layers.map((l) => l.name), ["A/Brilho"]);
  assert.deepEqual(camada(e, "A/Brilho").transform, [0, 0, 1, 0, 1, 0, -1, 0, 0, 10, 0, -1]);
});

test("I1 instance= com visible = false não entra; prefab ilegível ou em ciclo é erro com o caminho", () => {
  const oculto = importarTscn(CENA_INST(INST("A", ["visible = false"])), "c", mapa({ "res://pre.tscn": UM }));
  assert.equal(oculto.layers.length, 0);
  assert.match(erroDe(() => importarTscn(CENA_INST(INST("A")), "c", mapa({}))), /res:\/\/pre\.tscn/);
  const ciclo = CENA_INST(INST("A"));
  assert.match(erroDe(() => importarTscn(ciclo, "c", mapa({ "res://pre.tscn": ciclo }))), /ciclo/);
});

test("I1 instance= de PackedScene que não é .tscn (malha .glb): sem camadas e sem ler o arquivo", () => {
  const cena = CENA(EXT("PackedScene", "p", "res://x.glb"), RAIZ, INST("A"));
  const nunca = () => { throw new Error("leu o .glb"); };
  assert.equal(importarTscn(cena, "c", nunca).layers.length, 0);
});

test("I1 VFX_AoE real: AoE01 na origem e AoE02 deslocado 10 em x, com as camadas dos prefabs", () => {
  const cena = efeito("Scenes/VFX_AoE.tscn", "aoe"), a1 = efeito("Prefabs/AoE01.tscn"), a2 = efeito("Prefabs/AoE02.tscn");
  assert.equal(cena.layers.length, a1.layers.length + a2.layers.length);
  assert.deepEqual(camada(cena, "AoE01/Cylinder").transform, camada(a1, "Cylinder").transform);
  const c2 = camada(cena, "AoE02/" + a2.layers[0].name), t = a2.layers[0].transform;
  assert.deepEqual(c2.transform, t.slice(0, 9).concat([t[9] + 10, t[10], t[11]]));
  assert.ok(cena.camera && cena.glow, "câmera e glow da cena continuam");
});

test("T-13 editor: end e follow sobrevivem ao round-trip canônico", () => {
  const texto = serializar({
    id: "r", duration: 120, seed: 1,
    layers: [
      { type: "particles3d", start: 0, end: 90, follow: false, transform: [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0] },
    ],
  });
  assert.match(texto, /"end": 90/);
  assert.match(texto, /"follow": false/);
  assert.equal(canonico(texto), texto, "round-trip idempotente");
  assert.equal(JSON.parse(canonico(texto)).layers[0].end, 90);
});

test("DESC-015: instância herda transform da raiz do prefab quando omite o seu e sobrescreve se definir", () => {
  const preRaiz = CENA(
    NO("Raiz", "Node3D", undefined, ["transform = Transform3D(0, 0, 1, 0, 1, 0, -1, 0, 0, 0, 3, 0)"]),
    NO("Brilho", "GPUParticles3D", ".", ["transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0)"]));
  const base = mapa({ "res://pre.tscn": preRaiz });
  let leituras = 0;
  const lerContado = (res) => { leituras++; return base(res); };
  const cena = CENA_INST(
    INST("A"),
    NO("Grupo", "Node3D", ".", ["transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 10, 0, 0)"]),
    '[node name="B" parent="Grupo" instance=ExtResource("p")]\n\n',
    INST("C", ["transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 5, 0, 0)"]));
  const e = importarTscn(cena, "c", lerContado);
  assert.deepEqual(camada(e, "A/Brilho").transform, [0, 0, 1, 0, 1, 0, -1, 0, 0, 0, 3, -1]);
  assert.deepEqual(camada(e, "B/Brilho").transform, [0, 0, 1, 0, 1, 0, -1, 0, 0, 10, 3, -1]);
  assert.deepEqual(camada(e, "C/Brilho").transform, [1, 0, 0, 0, 1, 0, 0, 0, 1, 6, 0, 0]);
  assert.equal(leituras, 3);
});

const SUB = (tipo, id, linhas) => '[sub_resource type="' + tipo + '" id="' + id + '"]\n' + (linhas || []).join("\n") + "\n\n";
const PAREDE = (nome, z, tam) => [
  NO(nome, "StaticBody3D", ".", ["transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, " + z + ")"]),
  NO("Col", "CollisionShape3D", nome, ['shape = SubResource("' + tam + '")']),
];

function cenaComAlvo(opcoes) {
  const linhas = ['script = ExtResource("s")', 'impact_prefab = ExtResource("i")'];
  if (opcoes.speed !== undefined) linhas.push("speed = " + opcoes.speed);
  const blocos = [
    EXT("Script", "s", "res://Scripts/ProjectileMove.gd"),
    EXT("PackedScene", "i", "res://imp.tscn"),
    SUB("BoxShape3D", "b1", ["size = Vector3(4, 4, 1)"]),
    SUB("BoxShape3D", "b2", ["size = Vector3(4, 4, 2)"]),
    NO("P", "RigidBody3D", undefined, linhas),
    NO("Faisca", "GPUParticles3D", ".", ["lifetime = 0.5"]),
  ];
  return CENA(...blocos, ...(opcoes.extras || []));
}

test("DESC-016: quadro de impacto calculado pela velocidade e distância ao colisor StaticBody3D/BoxShape3D", () => {
  const ler = mapa({ "res://imp.tscn": SIMPLES });
  const rapido = importarTscn(cenaComAlvo({ speed: "20.0", extras: PAREDE("Alvo", -10.5, "b1") }), "p", ler);
  assert.equal(camada(rapido, "Faisca").end, 30);
  assert.equal(camada(rapido, "Impact/Brilho").start, 30);
  assert.equal(camada(rapido, "Impact/Brilho").transform[11], -10);

  const padrao = importarTscn(cenaComAlvo({ extras: PAREDE("Alvo", -10.5, "b1") }), "p", ler);
  assert.equal(camada(padrao, "Faisca").end, 60);
  assert.equal(camada(padrao, "Impact/Brilho").start, 60);
  assert.equal(camada(padrao, "Impact/Brilho").transform[11], -10);

  const perto = importarTscn(cenaComAlvo({ speed: "20.0", extras: [...PAREDE("Longe", -10.5, "b1"), ...PAREDE("Perto", -6, "b2")] }), "p", ler);
  assert.equal(camada(perto, "Impact/Brilho").start, 15);
  assert.equal(camada(perto, "Impact/Brilho").transform[11], -5);

  const atras = importarTscn(cenaComAlvo({ speed: "20.0", extras: PAREDE("Atras", 5, "b1") }), "p", ler);
  assert.equal(camada(atras, "Impact/Brilho").start, 90);
});
