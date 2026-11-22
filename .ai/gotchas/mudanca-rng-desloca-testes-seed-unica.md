---
type: Gotcha
title: "Mudança de RNG desloca testes estocásticos de seed única"
tier: semantic
applies_to: ["src/vfx_particles3d.c", "tests/test_*3d*.c", "tests/test_godot_ref.c"]
evidence_count: 2
supporting_sessions: [2026-11-21-01, 2026-11-21-04]
valid_from: 2026-11-21T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites:
  - _rules/test-policy.md
cited_by: []
---

# Mudança de RNG desloca testes estocásticos de seed única

## Sintoma
Ao alterar a quantidade ou a ordem dos sorteios de RNG por partícula em `src/vfx_particles3d.c` (ex.: `DESC-006`/`007` e `DESC-018` removendo `q->speed_mul`, de `13` para `12` sorteios), testes estocásticos com amostra pequena ou seed única (`tests/test_particles3d.c` com `amount = 200`, `tests/test_godot_ref.c` `AoE02 q90`) e `tests/fixtures/6h/baseline_srgb.txt` podem falhar por deslocamento amostral, mesmo quando a física e os comparadores multi-seed (`comparar_*`) passam.

## O que NUNCA fazer
- Trocar a seed por outra "seed sortuda" (`seed 4` → `seed 2`) para fazer um teste estocástico passar sem corrigir a fragilidade amostral.
- Usar divisão inteira truncada (`soma.r /= nseeds`) ao calcular média multi-seed de cores RGB (enviesa o valor para baixo).
- Regravar `tests/fixtures/6h/baseline_srgb.txt` sem mudança intencional e auditada na sequência determinística.

## Solução canônica
1. Em testes de distribuição geométrica (`test_cone_spread`), aumente a amostra (`amount = 800` mantendo `seed = 4`) em vez de escolher outra seed.
2. Em comparações estatísticas contra oráculo (`tests/test_godot_ref.c`), use média arredondada com `lround((double)soma / nseeds)` sobre seeds espaçadas (`100000 * s + 7`) e registre a mudança em `tests/fixtures/godot_ref/LEIAME.txt` e na ADR `0005`.
3. Só revalide `baseline_srgb.txt` com `VFX_UPDATE_BASELINE=1` quando a mudança de RNG for intencional e confirmada nos comparadores de paridade.
