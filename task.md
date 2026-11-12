---
workstream_id: paridade-impactos-3d
active_lote: null
terminal_state: completed
from_agent: coordinator (Antigravity)
to_agent: next-maker
updated_at: 2026-11-12
claim_policy: claim
last_commit: 6a0646f
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="paridade-impactos-3d" active_lote="null" terminal_state="completed" target_agent="coordinator">
Paridade 6/6 dos Impactos 3D no Envelope Tardio (vfx_Projectile01_Impact e vfx_Projectile02_Impact) concluída:
Oráculo Godot 4.7.2 em 144 seeds (projectile_impact_late.json) com SE <= 2.89% (teto 5%) e 0 máscaras vazias.
Runtime C99 (medir_projectile_impact_late_runtime) e comparador estrito (comparar_projectile_impact_late.py) implementados.
Todas as 6 medições em q20, q25 e q30 alcançaram PASS em [0.85, 1.15] com razões entre 0.964 e 1.004 (desvio máximo <= 3.6%).
Portões: desktop 87/87, web 1/1, check_rules 0 violações, git_check OK.
</handoff_baton>

## 1. Estado Consolidado da Workstream

- [x] [measured] **Lote 1: Diagnóstico e Oráculo Tardio 144 seeds** (`e96962c`):
  - 13/17 nós extintos nos quadros 20+; sinal mantido por Fire e ImpactParticlesBright.
  - Fixture `projectile_impact_late.json` com SE $\le 2.89\%$ em 144 seeds. Detalhes em `.ai/sessions/2026-11-12-03-lote-impactos-oraculo-tardio-144.md`.
- [x] [measured] **Lote 2: Runtime C99 e Comparador Estrito (Paridade 6/6)**:
  - Runtime C99 `medir_projectile_impact_late_runtime.c` (buffer estático, 0 allocs).
  - Comparador `comparar_projectile_impact_late.py` e 24 testes unitários em `tests/test_comparar_projectile_impact_late.py`.
  - Medição real 144 seeds: razões 1.004, 0.993, 0.989 (Impact01) e 1.001, 0.964, 0.983 (Impact02).
  - Portão: desktop 87/87, web 1/1, check_rules 0 violações. Detalhes em `.ai/sessions/2026-11-12-04-lote-impactos-runtime-comparador.md`.

## 2. Próximos Alvos

1. Prefabs residuais da Fase 6: `VFX_Aura` e `VFX_Slash`.
2. Monitoramento de estabilidade do strip web (1/1).

## 3. Portão e Regras

- Portão: `ctest --test-dir build/desktop --output-on-failure`, `ctest --test-dir build/web --output-on-failure` e `python tools/check_rules.py`.
- Limites: arquivos $\le 500$L, funções $\le 30$L, parâmetros $\le 4$, sem alocações dinâmicas no frame loop.
- Anti-Burn: Triunvirato headless via `tools/dispatch.ps1`.

## 4. Verbatim Residue

<verbatim_residue>
- `ctest --test-dir build/desktop --output-on-failure`
- `ctest --test-dir build/web --output-on-failure`
- `python tools/check_rules.py`
- `python tests/test_git_check.py`
- `python tools/godot_ref/comparar_projectile_impact_late.py tests/fixtures/godot_ref/projectile_impact_late.json <csv>`
- `build/desktop/medir_projectile_impact_late_runtime.exe 1 144`
- `e96962c`
- `cb26ead`
</verbatim_residue>
