---
workstream_id: routing-aa-v5-0-1
active_lote: null
terminal_state: completed
from_agent: compact (Gemini 4 Hydrogen Medium)
to_agent: coordinator
updated_at: 2026-11-13
claim_policy: offer_not_claim
last_commit: 32f8e46
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="routing-aa-v5-0-1" active_lote="null" terminal_state="completed" target_agent="coordinator">
Calibração da esteira AA v5.0.1 concluída em `32f8e46`: `CLAUDE.md`, `.ai/_rules/model-routing.md`, decisão `0003` e `tools/dispatch.ps1` integrados ao `advise.py` (Hydrogen/Fable/Sol, `xhigh`/`max` preservado no Codex, guarda anti-inversão no juiz). Portão [measured] 2026-11-13: desktop 88/88, web 2/2, `check_rules.py` 0 violações, `test_git_check.py` OK, todos exit 0.
</handoff_baton>

## 1. Estado Terminal Consolidado

- [x] [measured] **Esteira AA v5.0.1 e `tools/dispatch.ps1`** — integrado ao `advise.py` com guarda anti-inversão, Gemini CLI (`hydrogen`) e slugs `gpt-6.1-*` — `32f8e46` — detalhes em `.ai/sessions/2026-11-13-01-compact-routing-aa-v5.md`.
- [x] [reported] **/reflect de fechamento v0.1.0** — consolidação de evidências e gotcha `sincronia-multi-camada-listas-manuais` — detalhes em `.ai/sessions/2026-11-12-09-reflect-fechamento-v0-1-0.md`.
- [x] [reported] **Parâmetros 3D no painel** — `particles3d_slots` e `trail3d_slots` (`3` mutantes mortos) — `8836515` — detalhes em `.ai/sessions/2026-11-12-08-lote-schema-3d-painel.md`.
- [x] [reported] **Blindagem Web/WASM e Paridade Godot 4.7.2** — `22f6d17`, `8af9b0c`, `6a0646f`, `f2ff3c1`, `2ab6621` — detalhes em `.ai/concepts/historico-e-decisoes.md`.

## 2. Próximos Candidatos (aguardam aprovação)

1. **Paridade fora do portão:** o CTest roda só os testes unitários dos comparadores; nenhum `add_test` roda `medir_sparks_runtime` nem `medir_projectile_impact_late_runtime` contra as fixtures Godot.
2. **Lacunas de sincronia:** `test_schema` não percorre as chaves de `vfx_schema_json()` (`screen` fora de `TYPES`); `TIPOS_DE_CAMADA` sem os tipos 3D.
3. **Validação em voo do `gemini -y -p " "`:** confirmado em `-DryRun` e `gemini --help`; validar execução real no primeiro lote `js`/`visual` via `tools/dispatch.ps1`.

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
- `32f8e46`
- `8836515`
</verbatim_residue>
