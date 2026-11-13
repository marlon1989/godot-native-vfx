---
workstream_id: paridade-godot-ctest
active_lote: null
terminal_state: completed
from_agent: Gemini 4 Hydrogen (High)
to_agent: coordinator
updated_at: 2026-11-13
claim_policy: offer_not_claim
last_commit: dda867f
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="paridade-godot-ctest" active_lote="null" terminal_state="completed" target_agent="coordinator">
Paridade Godot integrada ao portão desktop em `dda867f`: `tests/run_paridade.py`, `tests/test_run_paridade.py`, `CMakeLists.txt` (`run_paridade`, `paridade_sparks`, `paridade_projectile`, `paridade_projectile_impact_late`) e `.ai/_rules/test-policy.md`. Maker `fable medium`, `@checker` `fable high` (`APPROVE`), mutantes mortos em `src/vfx_particles3d.c` (`collide()` e `move()`) e no runner. Portão [measured] 2026-11-13: desktop 92/92 (672,21 s), web 2/2 (1,43 s), `check_rules.py` 0 violações, `test_git_check.py` OK, todos exit 0.
</handoff_baton>

## 1. Estado Terminal Consolidado

- [x] [measured] **Paridade Godot no `CTest`** — `run_paridade`, `paridade_sparks` (33,71 s), `paridade_projectile` (222,81 s) e `paridade_projectile_impact_late` (250,07 s); desktop 92/92 e web 2/2 PASS — `dda867f`.
- [x] [measured] **Esteira AA v5.0.1 e `tools/dispatch.ps1`** — integrado ao `advise.py` com guarda anti-inversão, Gemini CLI (`hydrogen`) e slugs `gpt-6.1-*` — `32f8e46` — detalhes em `.ai/sessions/2026-11-13-01-compact-routing-aa-v5.md`.
- [x] [reported] **/reflect de fechamento v0.1.0** — consolidação de evidências e gotcha `sincronia-multi-camada-listas-manuais` — detalhes em `.ai/sessions/2026-11-12-09-reflect-fechamento-v0-1-0.md`.
- [x] [reported] **Parâmetros 3D no painel** — `particles3d_slots` e `trail3d_slots` (`3` mutantes mortos) — `8836515` — detalhes em `.ai/sessions/2026-11-12-08-lote-schema-3d-painel.md`.
- [x] [reported] **Blindagem Web/WASM e Paridade Godot 4.7.2** — `22f6d17`, `8af9b0c`, `6a0646f`, `f2ff3c1`, `2ab6621` — detalhes em `.ai/concepts/historico-e-decisoes.md`.

## 2. Próximos Candidatos (aguardam aprovação)

1. **Lacunas de sincronia:** `test_schema` não percorre as chaves de `vfx_schema_json()` (`screen` fora de `TYPES`); `TIPOS_DE_CAMADA` sem os tipos 3D.
2. **Desbloqueio de provedores em `tools/dispatch.ps1`:** em voo real (`2026-11-13`), `hydrogen` (`gemini -y -p " "`) falhou por ausência de `GEMINI_API_KEY` e `sol` (`codex exec -m gpt-6.1-sol`) retornou `400 model_not_found` para conta ChatGPT; apenas `fable` rodou.
3. **Tempo do portão Projectile:** `paridade_projectile` + `paridade_projectile_impact_late` somam ~473 s dos 672 s do `desktop` porque `load_effect()` chama `vfx_load_json()` a cada seed (`1..144`), recarregando texturas/malhas repetidamente.

## 3. Portão e Regras

- Portão: os 4 comandos do `<verbatim_residue>`, todos com exit 0.
- Limites: arquivos $\le 500$L, funções $\le 30$L, parâmetros $\le 4$, sem alocação dinâmica no frame loop.
- Anti-Burn: Triunvirato headless via `tools/dispatch.ps1` (`advise.py`, failover `fable -> hydrogen -> sol`).

## 4. Verbatim Residue

<verbatim_residue>
- `cmake --workflow --preset desktop`
- `cmake --workflow --preset web`
- `python tools/check_rules.py`
- `python tests/test_git_check.py`
- `dda867f`
- `32f8e46`
- `8836515`
</verbatim_residue>
