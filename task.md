---
workstream_id: paridade-godot
active_lote: null
terminal_state: completed
from_agent: coordinator (Antigravity)
to_agent: next-maker
updated_at: 2026-11-12
claim_policy: offer_not_claim
last_commit: e4fef9a
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="paridade-godot" active_lote="null" terminal_state="completed" target_agent="coordinator">
Paridade dos 8 prefabs canônicos do Godot 4.7.2 e VFX_Sparks concluída e blindada:
- AoE (AoE01, AoE02): AoE a–d PASS.
- Projectile (Projectile01, Projectile02, Muzzle01, Muzzle02): 12/12 medidas PASS em [0.85, 1.15].
- VFX_Sparks (Sparks01, Sparks02): 6/6 medidas PASS em 144 seeds com SE <= 5%.
- Impactos Tardios (Impact01, Impact02 q20/q25/q30): 6/6 medidas PASS em 144 seeds (razões 0.964 a 1.004).
Portões: desktop 87/87, web 1/1, check_rules 0 violações, git_check OK.
</handoff_baton>

## 1. Estado Terminal Consolidado

- [x] [measured] **Impactos 3D Tardios 6/6 (144 seeds)** (`6a0646f`): 6/6 medidas PASS em [0.85, 1.15]; razões entre 0.964 e 1.004; runtime C99 sem alocação dinâmica; 24 testes unitários; desktop 87/87. Detalhes: `.ai/sessions/2026-11-12-04-lote-impactos-runtime-comparador.md`.
- [x] [measured] **Oráculo e Diagnóstico Impactos 144 seeds** (`e96962c`): fixture `projectile_impact_late.json` em 144 seeds com $SE \le 2.89\%$; diagnóstico de 13 nós extintos e 4 ativos no q20+. Detalhes: `.ai/sessions/2026-11-12-03-lote-impactos-oraculo-tardio-144.md`.
- [x] [measured] **Paridade 6/6 VFX_Sparks (144 seeds)** (`f2ff3c1`): 6/6 medições PASS em [0.85, 1.15]; eixos ex/ey e atenuação calibrados; desktop 85/85. Detalhes: `.ai/sessions/2026-11-12-01-lote-sparks-paridade-6-6.md`.
- [x] [measured] **Projectile 12/12 Paridade Godot** (`2ab6621`): 12/12 medidas em [0.85, 1.15]; Bézier adaptativo e mips Godot. Detalhes: `.ai/sessions/2026-11-11-04-lote-projectile-12-12-godot.md`.
- [x] [measured] **Linearização Trail3D** (`65a34a2`) e **Física Partículas 3D (step_one)** (`a6d9fd3`): interpolação suave em accelerate e damp.
- [x] [reported] Lotes anteriores consolidados em `.ai/concepts/historico-e-decisoes.md` e `.ai/sessions/`.

## 2. Próximos Alvos

1. Monitoramento e testes de estresse de estabilidade do strip web (1/1).
2. Validação da suite completa no navegador / painel web interativo.

## 3. Portão e Regras

- Portão: `ctest --test-dir build/desktop --output-on-failure`, `ctest --test-dir build/web --output-on-failure` e `python tools/check_rules.py`.
- Limites: arquivos $\le 500$L, funções $\le 30$L, parâmetros $\le 4$, sem alocações dinâmicas no frame loop.
- Anti-Burn: Triunvirato headless via `tools/dispatch.ps1`.

## 4. Verbatim Residue

<verbatim_residue>
- `cmake --build build/desktop`
- `ctest --test-dir build/desktop --output-on-failure`
- `ctest --test-dir build/web --output-on-failure`
- `python tools/check_rules.py`
- `python tests/test_git_check.py`
- `build/desktop/medir_projectile_impact_late_runtime.exe 1 144`
- `python tools/godot_ref/comparar_projectile_impact_late.py tests/fixtures/godot_ref/projectile_impact_late.json`
- `e96962c`
- `6a0646f`
- `e4fef9a`
</verbatim_residue>
