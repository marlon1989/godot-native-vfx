---
type: Session
title: "2026-11-04 — Testes T1–T4, correções do check_rules, divisão de testes e roteamento por rota"
consolidated_by: agent
model: claude-haiku-5-5
abstract: "Commits 2243fb5 (T1–T4), 81730d0 (13 violações do check_rules), 39bcb42 (split de test_godot_import.js), 0164ac0 (roteamento por rota). Portão 60/60 e web exit 0."
keep_tokens: "2243fb5, 81730d0, 39bcb42, 0164ac0, aoe.json, check_rules, VFX_ALLOW_SKIP, VFX_UPDATE_BASELINE, model-routing, 60/60"
valid_from: 2026-11-04T00:00:00Z
valid_to: null
cites: [.ai/_rules/model-routing.md, .ai/_rules/coding-standards.md, .ai/_rules/test-policy.md]
cited_by: []
---

# Sessão 2026-11-04 — Testes T1–T4 e roteamento por rota

## Decisões
- Node é obrigatório na configuração do CMake; `VFX_ALLOW_SKIP` libera só o aviso (T1).
- Fixtures em LF por `.gitattributes`; `tools/regen_fixtures.js` só grava com `VFX_UPDATE_BASELINE=1` (T2).
- `check_rules.py` mede funções ≤ 30, parâmetros ≤ 4 e arquivos ≤ 500; exceções só em `.vfx-check-waivers`, escritas pelo usuário (T3).
- Oráculo do Godot 4.7.2 versionado em `tests/fixtures/godot_ref/aoe.json`, com tolerâncias ±6 por canal e ±2 px fixadas antes de medir (T4).
- Regra de roteamento por rota em `.ai/_rules/model-routing.md`; a tabela é recomendação, ainda não medida.

## Marcos
- `2243fb5`: T1–T4 implementados. [measured] T1: sem Node, configure falha com exit 1; com `VFX_ALLOW_SKIP`, exit 0. [measured] T4: AoE01 e AoE02 nos quadros 70 e 90 passam; o mutante da segunda conversão da H3 falha nos 4 casos.
- `81730d0`: 13 violações do check_rules corrigidas sem exceções. [measured] checker 0 violações.
- `39bcb42`: `test_godot_import.js` (500 linhas) dividido em 3 arquivos e `godot_import_util.js`. [measured] os 32 testes são os mesmos e passam.
- `0164ac0`: `.ai/_rules/model-routing.md`, ponteiro no `index.md` e regra 6 no `CLAUDE.md`.
- [measured] portão: 58/58 após T1–T4 e após `81730d0`; 60/60 após `39bcb42` (2 entradas novas no ctest); web exit 0 nos três.

## Pendente
- Teto de SessionStart: a soma inline de `CLAUDE.md`, `AGENTS.md`, `.ai/index.md`, `PROJECT_MEMORY.md` e `task.md` passa dos 10.000 caracteres (ver `task.md`).
