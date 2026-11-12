---
workstream_id: schema-3d-painel
active_lote: null
terminal_state: completed
from_agent: reflect (Claude Fable 5.2 high)
to_agent: coordinator
updated_at: 2026-11-12
claim_policy: offer_not_claim
last_commit: 8836515
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="schema-3d-painel" active_lote="null" terminal_state="completed" target_agent="coordinator">
v0.1.0 fechada: parâmetros 3D no painel (`8836515`), paridade Godot 4.7.2 medida (Projectile 12/12, Sparks 6/6, Impactos 6/6) e Blindagem Web/WASM. `/reflect` 2026-11-12-09 consolidou a memória SEM commit: árvore suja só em `.ai/`, `PROJECT_MEMORY.md` e `task.md`.
Portão: [measured] 2026-11-12 sobre `bed9bdc` + memória do /reflect: desktop 88/88, web 2/2, `check_rules.py` 0 violações, `test_git_check.py` OK, todos exit 0.
</handoff_baton>

## 1. Estado Terminal Consolidado

- [x] [reported] **/reflect de fechamento** (sem commit): evidências somadas em decisão 0003 (11), `model-routing` (15), gotcha do mutante (9) e ciclo de lote (15); gotcha novo `sincronia-multi-camada-listas-manuais`. Detalhes: `.ai/sessions/2026-11-12-09-reflect-fechamento-v0-1-0.md`.
- [x] [reported] **Parâmetros 3D no painel** (`8836515`): `particles3d_slots` e `trail3d_slots` em `src/vfx_params.c`, `length_seconds` apagado ao editar `length`; 3 mutantes mortos. Detalhes: `.ai/sessions/2026-11-12-08-lote-schema-3d-painel.md`.
- [x] [reported] **CSS 3D e palco/tira** (`22f6d17`) e **estresse WASM** (`8af9b0c`): sessões `2026-11-12-07` e `2026-11-12-06`.
- [x] [reported] **Impactos 6/6** (`6a0646f`, `e96962c`), **Sparks 6/6** (`f2ff3c1`), **Projectile 12/12** (`2ab6621`); lotes anteriores em `.ai/concepts/historico-e-decisoes.md`.

## 2. Próximos Candidatos (achados do /reflect, aguardam aprovação)

1. **Paridade fora do portão:** o CTest roda só os testes unitários dos comparadores; nenhum `add_test` roda `medir_sparks_runtime` nem `medir_projectile_impact_late_runtime` contra as fixtures Godot. Regressão é pega pelo snapshot `baseline6g`, regravado em `f2ff3c1`.
2. **Lacunas de sincronia:** `test_schema` não percorre as chaves de `vfx_schema_json()` (`screen` fora de `TYPES`); `TIPOS_DE_CAMADA` sem os tipos 3D (decisão ou esquecimento?).
3. **Tabela de rotas defasada:** rotas `runtime-comparador` e `maker-sol` e o maker `sonnet` não existem em `.ai/_rules/model-routing.md`; `tools/dispatch.ps1` usa `gpt-5.6-sol`, a tabela diz `GPT-6.1 Sol`.

## 3. Portão e Regras

- Portão: os 4 comandos do `<verbatim_residue>`, todos com exit 0.
- Limites: arquivos $\le 500$L, funções $\le 30$L, parâmetros $\le 4$, sem alocação dinâmica no frame loop.
- Anti-Burn: Triunvirato headless via `tools/dispatch.ps1` (`auto`: `fable -> sonnet -> sol`).

## 4. Verbatim Residue

<verbatim_residue>
- `cmake --workflow --preset desktop`
- `cmake --workflow --preset web`
- `python tools/check_rules.py`
- `python tests/test_git_check.py`
- `8836515`
- `22e4dfb`
- `22f6d17`
- `bed9bdc`
</verbatim_residue>
