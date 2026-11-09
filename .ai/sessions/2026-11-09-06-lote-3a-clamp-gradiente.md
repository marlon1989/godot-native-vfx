---
type: Session
title: "2026-11-09 — Lote 3a: gradiente 2D com wrap em clamp (arquivada do commit)"
consolidated_by: agent
model: claude-haiku-5-5
abstract: "Lote 3a em 1a93d6c: textura de gradiente 2D com wrap em clamp; topo do Cylinder do AoE01 a 0-3 px do Godot 4.7.2."
summary: "Arquivada a partir da mensagem do commit, sem sessão própria na época. O repeat padrão do raylib puxava o texel da outra ponta da máscara na amostra bilinear da borda, gerando anel duro na boca do Cylinder. Com clamp, o topo fica a 0-3 px e o anel some. Teste de GPU com controle positivo; mutantes sem clamp e sem desenho caem. checker-critical APPROVE rodada 2. Não re-medido nesta arquivação."
keep_tokens: "1a93d6c, 3a, clamp, repeat do raylib, gradiente 2D, Cylinder AoE01, checker-critical APPROVE rodada 2"
valid_from: 2026-11-09T00:00:00Z
valid_to: null
cites: [.ai/sessions/2026-11-09-05-lote-a2-fechado.md]
cited_by: []
---

# Sessão 2026-11-09 — Lote 3a (arquivada do commit `1a93d6c`)

## Estado registrado
- Commit `1a93d6c` (runtime): textura de gradiente 2D com wrap em clamp.
- Causa: o `repeat` padrão do raylib fazia a amostra bilinear da borda puxar o texel da outra ponta da máscara. Sintoma: anel duro na boca do Cylinder do AoE01 e topo 8-10 px acima do Godot 4.7.2.
- Resultado reportado: topo a 0-3 px, anel some.
- Teste de GPU com controle positivo; mutantes sem clamp e sem desenho caem.
- Checker-critical: APPROVE na rodada 2.
- [not verified nesta arquivação] Números vêm da mensagem do commit; não foram re-medidos.
