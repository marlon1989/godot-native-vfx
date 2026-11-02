---
type: Concept
title: Visão Geral da Arquitetura
pinned: false
tier: semantic
abstract: "Efeito = pilha de camadas numa timeline em frames; runtime wasm, painéis HTML, servidor Python e fases 0–5."
summary: "Camadas: partículas, flipbook, rastro, flash, tela e shader. Navegador (painéis + vfx.c/wasm), servidor local Python e arquivos no git (vfx/*.json, shaders/*.fs, sprites/). Fases 0–5 em PLANO_VFX.md; trabalhar uma por vez."
applies_to: [architecture]
paths: ["PLANO_VFX.md"]
enforced_by: none
evidence_count: 1
valid_from: 2026-11-02T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites:
  - decisions/0001-stack-architecture.md
cited_by: []
---

# Visão Geral da Arquitetura

## Subsistemas
- **Runtime (`vfx.c`, wasm/nativo):** simula e desenha camadas; captura a tira de PNG.
- **Painéis (HTML/JS):** timeline, controles gerados por esquema, editores de curva e gradiente (Fase 4).
- **Servidor local (Python):** serve página e wasm, grava arquivos e avisa mudanças em disco.
- **Arquivos no git:** `vfx/*.json`, `shaders/*.fs`, `sprites/`.

## Fases
0 Base web · 1 Flipbook e flash · 2 Partículas · 3 Shaders · 4 Timeline e editores · 5 Rastros e tela. Cada fase só termina quando o critério de pronto de `PLANO_VFX.md` passa no navegador; antes de começar uma fase, apresente o plano e espere aprovação.
