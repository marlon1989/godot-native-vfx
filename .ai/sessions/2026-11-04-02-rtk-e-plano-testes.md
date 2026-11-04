---
type: Session
title: "2026-11-04 — RTK enxuto e plano de testes T1–T4"
consolidated_by: agent
model: claude-opus-5-5
abstract: "Bloco RTK do CLAUDE.md reduzido (8298→3506 B) com hook global; análise das regras de teste do rea-launcher-sdk e plano T1–T4 aguardando aprovação."
keep_tokens: "f6cc6be, rtk init -g --hook-only, VFX_ALLOW_SKIP, VFX_UPDATE_BASELINE, check_rules.py, .vfx-check-waivers, test_godot_ref.c"
valid_from: 2026-11-04T00:00:00Z
valid_to: null
cites: []
cited_by: []
---

# Sessão 2026-11-04 — RTK e plano de testes

## Decisões
- Bloco RTK do `CLAUDE.md` reduzido a 6 linhas; hook global instalado (só hook, sem RTK.md). Commit `f6cc6be`.
- Referência do Godot vira números versionados; o teste C compara sempre, o Godot só regenera.

## Pendente
- Plano T1–T4 (ver `task.md`) aguarda aprovação; T3 depende de exceções aprovadas pelo usuário.
