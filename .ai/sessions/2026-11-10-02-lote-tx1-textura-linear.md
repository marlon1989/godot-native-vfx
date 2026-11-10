---
consolidated_by: agent
model: claude-haiku-5-5
date: 2026-11-10
workstream: costuras-maquinas-estado
abstract: "Lote TX1 em 6356686: textura de particula 3D filtrada em linear (mipmaps em gama, como o Godot). ImpactParticles q40 0,825->1,001; checker APPROVE rodada 3. BB1 pendente."
summary: "Sessao 2026-11-10-02: memoria em c4f840f; Lote TX1 em 6356686, material padrao em modo linear filtra ja em linear. ImpactParticles q35/q40/q45 0,999/1,001/0,996; ImpactFlare q40 0,834->0,865 sem BB1. Checker-critical BLOCK rodadas 1 e 2 (so testes), APPROVE rodada 3. Projectile muda sem referencia Godot. BB1 aguarda decisao."
keep_tokens: "6356686, c4f840f, TX1, ImpactParticles q40 1,001, ImpactFlare q40 0,865, BB1 pendente, Projectile, 80/80, 1/1, check_rules 0, 0,825"
redaction_gate: clean [measured] (gitleaks ausente; grep -nE sobre task.md, PROJECT_MEMORY.md e este snapshot: exit 1, sem ocorrências)
---

# Sessão 2026-11-10-02 — Lote TX1: textura de partícula 3D filtrada em linear

## Medido
- Causa do ImpactParticles q40 (0,825): o runtime convertia a textura para linear depois do filtro. Experimento revertido, 24 seeds, quadros 30–50: mipmaps gerados em linear dão q40 1,53; mipmaps ponderados por alfa (`ImageMipmaps`) dão 2,09; média simples em gama com filtro em linear dá q40 1,001.
- `python tools/godot_ref/comparar_aoe.py <scratch>/m/godot <scratch>/tx1/nossa`, árvore com `src/` de 6356686 (medido pelo manager na rodada 3):
  - `c ImpactParticles q35: média nossa 6567.83 | média Godot 6575.67 (SE 2.12%) | razão 0.999 (aceita 1 ± 0.15) -> aprovado`
  - `c ImpactParticles q40: média nossa 7315.04 | média Godot 7310.83 (SE 3.42%) | razão 1.001 (aceita 1 ± 0.15) -> aprovado`
  - `c ImpactParticles q45: média nossa 2239.17 | média Godot 2247.25 (SE 2.98%) | razão 0.996 (aceita 1 ± 0.15) -> aprovado`
  - `c ImpactFlare q35: média nossa 12189.62 | média Godot 13887.88 (SE 2.86%) | razão 0.878 (aceita 1 ± 0.15) -> aprovado`
  - `c ImpactFlare q40: média nossa 1559.79 | média Godot 1804.21 (SE 2.58%) | razão 0.865 (aceita 1 ± 0.15) -> aprovado`
  - `c ImpactFlare q45: média nossa 0.00 | média Godot 0 (não mensurável) -> não mensurável`
  - `d AoE01 seed 1 q45`: FALHA, sem mudança (fora do TX1).
- [reported] Cylinder q27/q28/q29 0,997/1,010/0,992 inalterado; ShockwaveGround q35/q40/q45 0,945/0,993/0,998 (checker, rodada 3).
- [reported] Portão final (rodada 3, checker-critical): desktop `100% tests passed out of 80` exit 0; web `100% tests passed out of 1` exit 0; `check_rules` 0 violações, 0 exceções usadas.
- [reported] Checker-critical: rodada 1 BLOCK (tolerância 2 deixava `sum/4` e `(sum+1)/4` vivos; sem teste da guarda do shader do usuário; sem teste do `ImageFormat`); rodada 2 BLOCK (dependência do arredondamento do mip gerado pela GPU, provada por emulação; TOL 1 mantida); rodada 3 APPROVE (casos de mip da GPU trocados por textura uniforme). Mutantes mortos pelo teste novo sozinho: `sum/4`, `(sum+1)/4`, sem guarda do shader do usuário, sem `ImageFormat`, srgb usando a variante linear, `vfx_3d_texture` devolvendo a linear.
- Sobrevivem (LOW): filtro bilinear no lugar de trilinear e `SetTextureFilter` removido no desktop (GL 3.3 já define `LINEAR_MIPMAP_LINEAR`; em web é necessário e não testado); chave de cache linear igual ao nome puro.

## Decisões
- Usuário aprovou TX1 e BB1 ("Aprovar os dois"), depois de ouvir que Projectile01/02 também mudam sem referência Godot. Só TX1 foi implementado e commitado.
- Tolerância 2 sugerida pelo checker na rodada 2 não foi aceita: a regra do projeto proíbe afrouxar tolerância. Corrigido trocando a textura dos casos de mip da GPU por uma uniforme.
- BB1 não iniciado. Aguarda decisão do usuário: fica descartado ou entra como lote próprio.

## Não verificado
- WebGL2 real: RGBA16F com mipmaps manuais e `highp` no sampler não rodaram num navegador.
- Driver que trunque o mip do `glGenerateMipmap`: só emulado.
- Se o Godot 4.7.2 arredonda com `+2` e como trata lado ímpar.
- Visual dos Projectile após TX1.
- Item d (cor do AoE01) não tratado.

## LOWs do checker (fora do bloqueio)
- `src/vfx_3d.c` com 470 linhas (regra de extração em 450).
- `uniform highp sampler2D texture0` no `HDR_LIN_SRC`: acréscimo do maker, fora do pedido.
- `test_srgb_igual` sem `ck(g > 0)` próprio.
- Comentário de `src/vfx_3d.h:14-18` sem a variante `#3`.

## Verbatim residue
- Commit `c4f840f` (memória de 2026-11-10); commit `6356686` (Lote TX1, 4 arquivos).
- Hashes: `src/vfx_3d.c` 70929499b9b63f38c41b9bfb5887d565271861cef0d39d619457f63a5f658f79; `src/vfx_material3d.c` 1c341e0239f8943f1197cacb096a423632cc16beb780c22a10887a9e0eb6425d.
- Mutante: `A linear, pixel da linha: obtido (91,91,91), oráculo 92.55`; `usuário texture0, linear: obtido (64,64,64), oráculo 137.21`; `PNG sem alfa, linear: obtido (30,30,30), oráculo 64.00`; `srgb A, cinza uniforme: obtido (13,13,13), oráculo 64.25`.
