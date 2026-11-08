---
type: Session
title: "2026-11-08 — Comparação AoE × Godot e Lote K (teto do tint)"
consolidated_by: agent
model: claude-haiku-5-5
abstract: "AoE01/AoE02 comparados com o Godot 4.7.2 em 100 quadros; Lote K em db020f9 sobe o teto do tint linear de 1024 para 65504; checker-critical APPROVE na rodada 1."
summary: "Quadros 65-95 idênticos ao Godot; carga e explosão divergem. Causa da cor das faíscas: VFX_TINT_MAX 1024 (C-H3-07). Lote K: 65504, oráculos T-K1/R7 antes da correção, portão desktop/web exit 0. Pendentes: strip instável, alcance das faíscas, cilindro, temporização."
keep_tokens: "db020f9, VFX_TINT_MAX 65504, C-H3-07, T-K1, R7 alfa 3, rtk err, strip instável, checker-critical APPROVE"
valid_from: 2026-11-08T00:00:00Z
valid_to: null
cites: [.ai/concepts/historico-e-decisoes.md]
cited_by: []
---

# Sessão 2026-11-08 — Comparação AoE × Godot e Lote K

## Comparação com o Godot
- [measured] Render do Godot 4.7.2 (RunRef, sem cenário, 100 quadros) e do nosso runtime (programa de rascunho no scratchpad, mesmo `vfx.c`, JSON de `tests/fixtures/6g`, câmera e glow da VFX_AoE, alvo de teste desligado). O painel do navegador ficou oculto e não desenha quadros.
- [measured] Quadros 65 a 95: MAD ≤ 0,2 nos dois efeitos. Oráculo T4 (quadros 70 e 90) continua batendo.
- Divergem: quadro 0 (o Godot já mostra o cilindro), carga (10 a 29), explosão (35 a 60): faíscas mais curtas, cilindro com anel duro na boca, clarão adiantado 1 quadro (camadas com delay de 0,5 s começam no 30 no nosso e no 31 no Godot), lâminas e halo menores.

## Lote K (rota `critico`, `db020f9`)
- Causa [measured]: `VFX_TINT_MAX = 1024` no shader padrão linear achatava a razão R/G da cor [5.5, 3, 2] (31 para 2,5): faíscas amarelas em vez de vermelhas.
- Mudança: 65504 (máximo do half float). Não mudam `u_hdr`, shaders portados nem modo srgb. Textos de C-H3-07 no `PLANO_VFX.md` e no histórico atualizados.
- Oráculo (Opus, high) antes da correção, vermelho no HEAD: T-K1 novo, R7/N1/N2 reescritos para 65504, R7 com alfa 3 (com 255, 65504 e "sem teto" davam 255), `h3_tabela.txt` regerada pelo `gen_h3.py`.
- [measured] Portão: `rtk err cmake --workflow --preset desktop` e `--preset web` exit 0; `python tools/check_rules.py` 0 violações. Aceite AoE02 quadros 20 e 45: cor média das faíscas a ±5 do Godot. AoE01 quadro 45: 9 a 10 por canal (acima de ±6).
- Checker-critical (Sonnet, xhigh): APPROVE na rodada 1; mutantes (1024, sem teto, 8, 5000, 8192, 16384, 70000, sem clamp 8) distinguidos; 65504 contra sem teto só no R7. LOWs: razão R/G e `[16]=[8]` redundantes em `test_linear_hdr.c`; falta uma linha sobre Inf no acúmulo aditivo no `PLANO_VFX.md:179`; blend alfa sobre Inf sem cobertura em WebGL.
- Rotas e modelos: oráculo Opus high, maker Sonnet high, checker-critical Sonnet xhigh; 1 rodada.

## rtk
- Hook global `rtk hook claude` reescreve git, ls, grep, read e wc pelo Bash. Não cobre cmake, ctest, python, node, a ferramenta PowerShell nem o painel Terminal. Decisão do usuário: prefixar o portão com `rtk err`.

## Pendências
- Teste `strip` instável: falhou 1 vez no portão do maker e 1 vez em 6 rodadas minhas ("seed 1 de novo difere da primeira captura"); 0 falhas em 20 com o HEAD e 0 em 20 com o Lote K. Efeito 2D, não usa o shader alterado. Invariante de determinismo: investigar.
- Alcance das faíscas, cilindro (anel e vida curta), temporização de ±1 quadro, halo e lâminas: sem lote.
