---
title: Remover elementos de layers[] em ablações desloca a seed por camada no runtime
evidence_count: 1
valid_from: 2026-11-18T00:00:00Z
valid_to: null
cites: [.ai/tasks/medicao-projeteis-compostos-24seeds.md, src/vfx_particles3d.c]
---

# Remover elementos de layers[] em ablações desloca a seed por camada no runtime

Em diagnósticos de ablação por remoção (`drop_*`), deletar objetos de `layers[]` no JSON desloca o índice `i` de todas as camadas seguintes. Como `vfx_p3d_reset` usa `vfx_layer_seed(effect_seed, layer)`, as camadas posteriores mudam de RNG sem terem relação com a camada removida.

**Why:** Na ablação de `vfx_Projectile01` (`seed 100007`), apagar `CapsuleDark` (`layers[1]`) deslocou `FloatingParticles` (`max R=238`) e apagar `FloatingParticles*` (`layers[4..5]`) alterou `Smoke` (`q35 d5: 58 -> 0`), criando falsos efeitos causais no runtime.

**How to apply:** Para silenciar camadas em ablações sem deslocar índices `i`, preserve todas as camadas no array `layers[]` e neutralize apenas a camada-alvo (ex.: `amount = 0` não passa no parser; use `color: [0,0,0,0]` ou `start` fora da janela avaliada) mantendo posições intactas.
