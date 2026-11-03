---
type: Session
title: "2026-11-03 — Fase 5: rastros, tela e efeitos de referência"
consolidated_by: agent
model: claude-haiku-5-5
abstract: "Fase 5 concluída e aprovada pelo usuário: editor amigável, rastro, camada screen e três efeitos de referência; tira capturada sobre o palco. Último commit 3f9fc45, ctest 24/24."
summary: "Plano trocou raygui por melhorias no editor HTML/JS. Etapas A–D (cc7fdbc, 85dec7f, 5113923, 70c7cf0) com maker e checker até APPROVE. Na revisão do usuário: tira legível (a4fff14), aberração com alfa máximo (a7ac0e1) e tira sobre o palco (26c2d25). Efeitos ajustados pelo usuário e aprovados em 3f9fc45. Todas as fases do plano entregues."
keep_tokens: "cc7fdbc, 85dec7f, 5113923, 70c7cf0, a4fff14, a7ac0e1, 26c2d25, 3f9fc45, 100% tests passed out of 24, vfx_capture_strip(every, on_stage), vfxcore linka stage, BLEND_ALPHA elevava alfa ao quadrado, vfx_seek(0) depois do load"
valid_from: 2026-11-03T18:00:00Z
valid_to: null
cites: [.ai/gotchas/load-json-mantem-frame.md]
cited_by: []
---

# Sessão 2026-11-03 — Fase 5

## Decisões
- raygui descartado: o editor continua em HTML/JS, com timeline, painel, atalhos e desfazer mais amigáveis (etapa A).
- Rastro: o ponto é função do frame (x = vx·t, y = vy·t + ½·g·t²); fita desenhada com rlgl, gradiente por vértice e largura afinando até 0 na cauda.
- Camada screen: shake A·(1−D)^elapsed com direção do xorshift da seed; pós em cadeia ping-pong; cópias com blend ONE/ZERO (`BLEND_ALPHA` elevava o alfa ao quadrado; HIGH do checker na etapa C). `vfx_present` faz o blit para a tela.
- Tira: `paste` (memcpy) no lugar de `ImageDrawImage`; `vfx_capture_strip(every, on_stage)`, e o editor captura sobre o palco porque pós-processamento (aberração) precisa de fundo opaco.
- `aberracao.fs`: alfa = máximo das três amostras.

## Marcos
- Etapas A–D commitadas com checker em APPROVE; correções da revisão do usuário sem checker.
- Usuário ajustou impacto e projétil no editor e aprovou os três efeitos (`3f9fc45`).

## Achados
- "Tira preta" era só exibição: PNG transparente encolhido sobre fundo #000.
- Ver `.ai/gotchas/load-json-mantem-frame.md`.
