---
workstream_id: vfx-reseed-paridade
active_lote: null
terminal_state: completed
from_agent: Gemini 4 Hydrogen (High)
to_agent: coordinator
updated_at: 2026-11-13
claim_policy: offer_not_claim
last_commit: a2e7bc9
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="vfx-reseed-paridade" active_lote="null" terminal_state="completed" target_agent="coordinator">
`vfx_reseed(seed)` implementado e integrado aos 3 medidores em `a2e7bc9`: profiling provou `draw0` (carga lazy pós-`vfx_load_json`) em 96,2% (`19,143 s` de `19,895 s`); `tests/test_reseed.c` garante equivalência RGBA byte a byte (`memcmp == 0`) e mata 6 mutantes isolados. Maker `fable medium`; `@checker` `fable high` bateu cota de 5h e acionou failover automático para `gpt-6.1-sol high` (`APPROVE`, 0 achados). Portão [measured] 2026-11-13: desktop 93/93 em `151,12 s` (`paridade_sparks` `4,80 s`, `paridade_projectile` `8,28 s`, `paridade_projectile_impact_late` `7,37 s`), web 2/2 (`1,38 s`), `check_rules.py` 0 violações, `test_git_check.py` OK.
</handoff_baton>

## 1. Estado Terminal Consolidado

- [x] [measured] **`vfx_reseed()` e otimização da paridade** — `reseed` (`3,01 s`), `paridade_sparks` (`4,80 s`), `paridade_projectile` (`8,28 s`), `paridade_projectile_impact_late` (`7,37 s`); desktop `93/93` em `151,12 s` e web `2/2` em `1,38 s` — `a2e7bc9`.
- [x] [measured] **Esteira Claude + Codex (`7787cf4`)** — validado em voo com failover real `fable -> gpt-6.1-sol high` (`codex-cli 0.169.0`) e aprovação estática — `7787cf4`.
- [x] [measured] **Paridade Godot no `CTest`** — `tests/run_paridade.py`, `tests/test_run_paridade.py`, `CMakeLists.txt` e `.ai/_rules/test-policy.md` — `dda867f`.
- [x] [measured] **Esteira AA v5.0.1 e `tools/dispatch.ps1`** — `32f8e46` — detalhes em `.ai/sessions/2026-11-13-01-compact-routing-aa-v5.md`.
- [x] [reported] **/reflect de fechamento v0.1.0 e lotes anteriores** — `8836515`, `22f6d17`, `8af9b0c`, `6a0646f`, `f2ff3c1`, `2ab6621` — detalhes em `.ai/concepts/historico-e-decisoes.md`.

## 2. Próximos Candidatos (aguardam aprovação)

1. **Lacunas de sincronia:** `test_schema` não percorre as chaves de `vfx_schema_json()` (`screen` fora de `TYPES`); `TIPOS_DE_CAMADA` (`web/timeline.js`) sem os tipos 3D (`particles3d`, `trail3d`).
2. **Dívidas secundárias registradas:** constante `q->base *= 0.70f` em `collide()` (`src/vfx_particles3d.c:253`, razão `1,131`) sem mutante dedicado; `trail3d` sem dupla conversão em modo linear (`R-H3-02` em `PLANO_VFX.md`).

## 3. Portão e Regras

- Portão: os 4 comandos do `<verbatim_residue>`, todos com exit 0.
- Limites: arquivos $\le 500$L, funções $\le 30$L, parâmetros $\le 4$, sem alocação dinâmica no frame loop.
- Anti-Burn: Headless Claude + Codex via `tools/dispatch.ps1` (`advise.py --google 0`, failover `fable -> sol -> haiku`).

## 4. Verbatim Residue

<verbatim_residue>
- `cmake --workflow --preset desktop`
- `cmake --workflow --preset web`
- `python tools/check_rules.py`
- `python tests/test_git_check.py`
- `a2e7bc9`
- `7787cf4`
- `dda867f`
</verbatim_residue>
