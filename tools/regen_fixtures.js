// T2: regenera as fixtures derivadas do importador (tests/fixtures/6g) pela mesma receita do teste:
// importarTscn + serializar, sem LF extra. Sem VFX_UPDATE_BASELINE=1 só confere (exit 1 se alguma diferir).
// Os oráculos independentes (6h2 glow_ref.txt, 6h3 h3_tabela.txt) e a base srgb (6h) NÃO são gerados aqui:
// vêm de modelos fora do código e nunca se regeneram para fazer um teste passar.
const fs = require("node:fs");
const path = require("node:path");
const { importarTscn } = require("../web/godot_import.js");
const { serializar } = require("../web/efeito.js");

const RAIZ = path.join(__dirname, "..");
const DEMO = path.join(RAIZ, "sprites", "demo");
const DIR = path.join(RAIZ, "tests", "fixtures", "6g");
const ARQUIVOS = [
  "Prefabs/AoE01.tscn", "Prefabs/AoE02.tscn", "Prefabs/vfx_Projectile01_Impact.tscn",
  "Prefabs/vfx_Projectile01_Muzzle.tscn", "Prefabs/vfx_Projectile02_Impact.tscn",
  "Prefabs/vfx_Projectile02_Muzzle.tscn", "Scenes/VFX_AoE.tscn", "Scenes/VFX_Projectile.tscn",
  "Scenes/VFX_Sparks.tscn",
];
const fixturePara = (rel) => "import_" + rel.replace("/", "_").replace(".tscn", ".json");
const ler = (rel) => fs.readFileSync(path.join(DEMO, rel), "utf8");

function gerar(rel) {
  return serializar(importarTscn(ler(rel), path.basename(rel, ".tscn"), (res) => ler(res.replace("res://", ""))));
}

// Nomes das fixtures cujo texto atual (lerAtual) difere da receita.
function diferentes(lerAtual) {
  return ARQUIVOS.filter((rel) => lerAtual(fixturePara(rel)) !== gerar(rel)).map(fixturePara);
}

function lerDoDisco(nome) {
  const arq = path.join(DIR, nome);
  return fs.existsSync(arq) ? fs.readFileSync(arq, "utf8") : null;
}

function main() {
  const difs = diferentes(lerDoDisco);
  if (process.env.VFX_UPDATE_BASELINE !== "1") {
    for (const nome of difs) console.log("DIFERE " + nome);
    console.log(difs.length + " de " + ARQUIVOS.length + " fixtures diferem (confira; VFX_UPDATE_BASELINE=1 grava)");
    return difs.length ? 1 : 0;
  }
  for (const rel of ARQUIVOS) {
    if (!difs.includes(fixturePara(rel))) continue;
    fs.writeFileSync(path.join(DIR, fixturePara(rel)), gerar(rel));
    console.log("GRAVADA " + fixturePara(rel));
  }
  console.log(difs.length + " fixtures regravadas; revise o git diff antes de commitar");
  return 0;
}

module.exports = { ARQUIVOS, fixturePara, gerar, diferentes };
if (require.main === module) process.exitCode = main();
