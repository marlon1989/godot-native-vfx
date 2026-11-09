---
type: Session
title: "2026-11-09 — Lote 3b: u_time dos materiais 3D é o quadro do efeito (arquivada do commit)"
consolidated_by: agent
model: claude-haiku-5-5
abstract: "Lote 3b em 827dc3a: u_time dos materiais 3D passa a ser o quadro do efeito; erro de área ShockwaveRings 38,5% -> 9,0%."
summary: "Arquivada a partir da mensagem do commit, sem sessão própria na época. O TIME dos Visual Shaders do Godot é global; o runtime contava do start da camada, defasando a rolagem das camadas com atraso. Medido contra o Godot 4.7.2 com 24 seeds: ShockwaveRings 38,5% -> 9,0%; HalfSphere 8,1% -> 3,5%. Shaders 2D seguem com o tempo da camada. checker-critical APPROVE rodada 1."
keep_tokens: "827dc3a, 3b, u_time, TIME global, ShockwaveRings, HalfSphere, 9,0%, 3,5%, test_tempo3d, checker-critical APPROVE rodada 1"
valid_from: 2026-11-09T00:00:00Z
valid_to: null
cites: [.ai/sessions/2026-11-09-03-lote-a1-quadro-do-start.md]
cited_by: []
---

# Sessão 2026-11-09 — Lote 3b (arquivada do commit `827dc3a`)

## Estado registrado
- Commit `827dc3a` (runtime): `u_time` dos materiais 3D é o quadro do efeito, não o do start da camada.
- Causa: o TIME dos Visual Shaders do Godot é global; o runtime contava do start da camada. Exemplo: ShockwaveRings do AoE01 (start 33, Speed 1,5, 0,825 de v).
- Medido contra o Godot 4.7.2, 24 seeds: erro de área ShockwaveRings 38,5% -> 9,0%; HalfSphere 8,1% -> 3,5%.
- Teste `test_tempo3d` com oráculo à mão. Shaders 2D seguem com o tempo da camada.
- Checker-critical: APPROVE rodada 1.
- [not verified nesta arquivação] Números vêm da mensagem do commit; não foram re-medidos.
