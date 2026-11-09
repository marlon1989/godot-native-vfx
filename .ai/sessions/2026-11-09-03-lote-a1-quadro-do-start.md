---
type: Session
title: "2026-11-09 — Lote A1: camada com start > 0 não desenha no quadro do start"
consolidated_by: agent
model: claude-haiku-5-5
abstract: "Lote A1 em 2ede389 e ajuste do test_tempo3d em 365e158; checker-critical rodada 1 BLOCK (teste fraco), rodada 2 APPROVE; A2 (curvas) proposto e não iniciado."
summary: "Camadas particles3d com start > 0 não desenham no quadro do start, como o Godot 4.7.2 com o atraso do PlayParticleSystems.gd. AoE01 q30 MAD 2,74 → 1,41. Mutante de teste fraco corrigido com duas camadas. test_tempo3d mede o q61. Portão 77/77 e 1/1. Pendentes: A2 (curvas em degraus), b-d da fidelidade, LOWs."
keep_tokens: "2ede389, 365e158, start > 0, quadro do start, PlayParticleSystems.gd, MAD 2,74 1,41, test_start_por_camada, test_tempo3d q61, checker-critical APPROVE rodada 2, A2 curvas, VFX_CURVE_SAMPLES 64"
valid_from: 2026-11-09T00:00:00Z
valid_to: null
cites: [.ai/concepts/historico-e-decisoes.md]
cited_by: []
---

# Sessão 2026-11-09 — Lote A1: quadro do start

## Diagnóstico
- [measured] Na comparação AoE01 × Godot 4.7.2, ImpactParticles, GroundMarkDark e GroundBeamDark (start 30) aparecem no quadro 30 no nosso e no 31 no Godot. ImpactFlare e as camadas de start 33 já batiam.
- [measured] Deslocar o start em +1 piora o casamento dos quadros 31–40: a linha do tempo já estava certa; só o quadro do start divergia.
- Causa: no `elapsed == 0` só existem partículas de idade 0 (`emit`, `b - t = 0`). O Godot não desenha esse quadro porque o atraso é `create_timer(delay)` + `restart()` em `sprites/demo/Scripts/PlayParticleSystems.gd`.

## Lote A1 (rota: gpu-cor/critico; `2ede389`)
- Correção: `src/vfx_3d.c`, em `vfx_3d_draw`, `if (start > 0 && frame == start) continue;`. Simulação inalterada.
- Teste vermelho antes da correção: `FAIL quadro 10: o quadro do start (> 0) não desenha a idade 0: esperado (0,0,0), obtido (255,255,255)`.
- [measured] AoE01 inteiro contra o filme do Godot (harness fora do repo): MAD q30 2,74 → 1,41 (critério ≤ 1,6); q28, q29, q31 e q32 iguais.
- Checker-critical rodada 1: BLOCK. Mutantes `start > 1`, `layers[k]` e `layers[0]` sobreviviam; corrigido com `test_start_por_camada` (duas camadas, prioridades invertidas). M3, M10, M11 e M4 vermelhos com o teste sozinho.
- Commit feito antes da rodada 2 por pedido explícito do usuário.

## Ajuste do test_tempo3d (`365e158`)
- O quadro 60 (start da camada 3b) não desenha mais; o assert virou letra morta. Movido para o quadro 61: u_time 61/60 s, u ≈ 0,758, escura; com o tempo da camada seria clara.
- [measured] Mutante do u_time pelo tempo da camada: r=255 no q61 e r=0 no q120, vermelho nos dois.
- Checker-critical rodada 2: APPROVE, só LOWs.

## Portão
- [measured] Antes do `2ede389`: desktop 77/77 exit 0, web 1/1 exit 0, check_rules 0 violações, 0 exceções.
- [measured] Antes do `365e158`: o mesmo resultado, medido na árvore com o ajuste.

## Pendente
- A2 (curvas): interpolação linear no lugar da amostra mais próxima. Proposto, não iniciado, aguarda aprovação.
- Fidelidade, subitens b (cilindro, quadros 27–29), c (halo e lâminas) e d (AoE01 quadro 45).
- LOWs do checker: ver `task.md`, seção 2.
