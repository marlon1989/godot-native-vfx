---
consolidated_by: agent
model: gpt-6-1-sol-medium
terminal_state: completed
abstract: "Compact 7787cf4/dda867f/a2e7bc9: Claude + Codex headless, paridade Godot no CTest e reseed; desktop 93/93 (151,12 s), web 2/2 (1,38 s)."
summary: "Consolida profiling draw0 (96,2%), vfx_reseed com equivalência RGBA e 6 mutantes mortos, paridade no CTest e failover real Fable high → Sol high (APPROVE). Portão a2e7bc9: desktop 93/93 em 151,12 s, web 2/2 em 1,38 s; check_rules e test_git_check exit 0."
keep_tokens: "7787cf4, dda867f, a2e7bc9, draw0, vfx_reseed, run_paridade.py, test_reseed.c, fable, gpt-6.1-sol, codex-cli >= 0.169.0"
redaction_gate: clean [measured]
---

# Compactação 2026-11-13 — Paridade CTest, reseed e failover

Rota: `memoria` (`tools/dispatch.ps1 -Role memory_compactor` → `gpt-6.1-sol medium`). Evidências `[measured]` colhidas nesta sessão sobre `a2e7bc9`; os workflows CMake não foram reexecutados após esta gravação de memória.

## Marcos

- `7787cf4` (`chore(routing)`): `tools/dispatch.ps1` restringiu headless a Claude + Codex (`advise.py --google 0`, `codex-cli >= 0.169.0`, `gpt-6.1-sol`), com failover em rate limit, auth e `model_not_found`. Hydrogen ficou restrito ao orquestrador/UI do Antigravity.
- `dda867f` (`test(parity)`): `CMakeLists.txt` integrou `tests/run_paridade.py` e `tests/test_run_paridade.py` (4 testes), registrando `run_paridade`, `paridade_sparks`, `paridade_projectile` e `paridade_projectile_impact_late` no CTest; atualizou `<verification_gate>` em `.ai/_rules/test-policy.md`. Mutantes mortos em `src/vfx_particles3d.c` (`collide()` e `move()`) e no runner.
- Portão inicial em `dda867f`: desktop 92/92 em `672,21 s`; `paridade_sparks` `33,71 s`, `paridade_projectile` `222,81 s`, `paridade_projectile_impact_late` `250,07 s`; web 2/2 em `1,43 s`.

## Profiling e otimização

`medir_projectile_runtime 1 10`: `19,895 s` acumulados. `draw0`, primeiro `vfx_draw()` pós-`vfx_load_json()` recarregando texturas/malhas liberadas, consumiu `19,143 s` (**96,2%**). Demais parcelas: `readback=0,588 s`, `load=0,076 s`, `seek=0,048 s`, `post=0,026 s`, `drawRest=0,014 s`.

`a2e7bc9` (`perf(parity)`) adicionou `void vfx_reseed(unsigned int seed);` em `src/vfx.h`/`src/vfx.c`, fora de `EXPORTED_FUNCTIONS`. `medir_sparks_runtime.c`, `medir_projectile_runtime.c` e `medir_projectile_impact_late_runtime.c` passaram a chamar `load_effect()` só em `k == first` e `vfx_reseed(seed)` em `k > first`.

`tests/test_reseed.c` verifica equivalência RGBA (`memcmp == 0`) contra `vfx_load_json()` limpo em `vfx_Projectile01_Impact`, `vfx_Projectile02_Muzzle`, `VFX_Sparks01` e `vfx/impacto.json`; cobre quadro 0 sem seek, limpeza de erro e no-op sem efeito.

Seis mutantes isolados de `vfx_reseed()` mortos por `ctest -R "^reseed$"`, todos `exit=8`: remoção da atualização de `c->seed`, `frame = 0`, `effect.seed = seed`, `resim()`, `last_error[0] = '\0'` e `if (!has_effect) return`.

## Esteira em voo real (`a2e7bc9`)

Rota `systems_critical_coder`: maker `fable (medium)` via `-Role systems_critical_coder`. Checker `-Agent fable -Effort high` atingiu o limite de 5h (`resets 2pm`); `tools/dispatch.ps1` acionou failover automático `fable -> gpt-6.1-sol (high)` com `OpenAI Codex v0.169.0`. Resultado: **APPROVE** (`HIGH: nenhum · MEDIUM: nenhum · LOW: nenhum`).

## Portão final [measured] — `a2e7bc9`

| Comando | Resultado | Exit |
|---|---|---|
| `python tools/check_rules.py` | 0 violações, 0 exceções usadas | 0 |
| `python tests/test_git_check.py` | Ran 2 tests in 0.493s / OK | 0 |
| `cmake --workflow --preset desktop` | 100% tests passed out of 93; `151,12 s` | 0 |
| `cmake --workflow --preset web` | 100% tests passed out of 2; `1,38 s` | 0 |

Desktop: `reseed` `3,01 s`; `paridade_sparks` `4,80 s`; `paridade_projectile` `8,28 s`; `paridade_projectile_impact_late` `7,37 s`.

## Handoff e redação

- `task.md`: `terminal_state: completed`, `active_lote: null`, `claim_policy: offer_not_claim`; abertos apenas Lacunas de sincronia e Dívidas secundárias.
- Redaction gate: varredura `rg -n` nos quatro arquivos tocados, com revisão das ocorrências; `keep_tokens` é metadado de retenção, sem credenciais.

<verbatim_residue>
- `cmake --workflow --preset desktop`
- `cmake --workflow --preset web`
- `python tools/check_rules.py`
- `python tests/test_git_check.py`
- `a2e7bc9`
- `dda867f`
- `7787cf4`
</verbatim_residue>
