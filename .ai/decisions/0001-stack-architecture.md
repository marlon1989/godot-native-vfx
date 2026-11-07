---
type: Decision
title: "0001 — Runtime em C + raylib/wasm, painéis HTML e servidor Python"
pinned: true
tier: semantic
abstract: "Runtime de VFX em C sobre raylib compilado para WebAssembly (WebGL2); painéis HTML/JS; servidor local Python; arquivos de texto no git."
summary: "Ferramenta web para efeitos e shaders 2D. Simulação de partículas na CPU (parâmetro = min, max, curva), shaders em GLSL puro com anotações que geram sliders, cabeçalho de versão por plataforma. O mesmo vfx.c roda depois no jogo desktop."
applies_to: [core, architecture]
enforced_by: none
evidence_count: 4
supporting_sessions: [2026-11-02, 2026-11-04-01, 2026-11-04-04, 2026-11-07-01]
generated:
  by: human:architect
  at: 2026-11-02T00:00:00Z
valid_from: 2026-11-02T00:00:00Z
valid_to: null
stale_after: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites:
  - _rules/critical-constraint.md
cited_by: []
---

# 0001 — Runtime em C + raylib/wasm, painéis HTML e servidor Python

## Status
Aceito e validado em produção (Fases 0–6H, T1–T4 e Lotes A–E entregues; `evidence_count: 4`).

## Contexto e Decisão
Precisamos criar efeitos e shaders 2D no navegador, com o mesmo runtime depois no jogo. Decisão: `vfx.c` + raylib (WebGL2 via Emscripten) simula e desenha; painéis em HTML/JS chamam a API de `vfx.h` (`vfx_load_json`, `vfx_set_param`, `vfx_set_uniform`, `vfx_play`, `vfx_seek`, `vfx_capture_strip`, `vfx_schema_json`); um servidor Python serve a página, grava arquivos ao salvar e avisa a página quando um arquivo muda em disco. Build com CMake + Emscripten.

## Alternativas Rejeitadas
- Partículas em GPU: só se um efeito passar de alguns milhares de partículas.
- Linguagem de shader própria e editor de shader por nós: GLSL em texto, com cabeçalho `#version 330` (desktop) ou `#version 300 es` (web).
- Inspector genérico: painel gerado de um esquema por tipo de camada.
