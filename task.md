---
workstream_id: fidelidade-godot
active_lote: null
terminal_state: completed
from_agent: coordinator (Antigravity)
to_agent: next-maker
updated_at: 2026-11-12
claim_policy: offer_not_claim
last_commit: 19beff6
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="fidelidade-godot" active_lote="null" terminal_state="completed" target_agent="coordinator">
Paridade 6/6 de VFX_Sparks (VFX_Sparks01 e VFX_Sparks02) em 144 seeds canônicas concluída e consolidada: todas as 6 medições em [0.85, 1.15] com SE <= 5%; portão desktop 85/85, web 1/1, check_rules 0 e test_git_check OK. Compact executado conforme regra do teto do bastão.
</handoff_baton>

## 1. Estado terminal consolidado

- [x] [measured] **Paridade 6/6 VFX_Sparks (144 seeds)** (`f2ff3c1`): 6/6 medições PASS em [0.85, 1.15]; eixos ex/ey, ricochete e atenuação calibrados; desktop 85/85, regras 0. Detalhes: `.ai/sessions/2026-11-12-01-lote-sparks-paridade-6-6.md`.
- [x] [measured] **Oráculo e Comparador VFX_Sparks (144 seeds)** (`0d3d4bb`): fixture canônica `sparks.json` em 144 seeds com $SE \le 5\%$ em 6 medições; runtime C `medir_sparks_runtime.c` e `comparar_sparks.py`; 20 testes em `tests/test_comparar_sparks.py`. Detalhes: `.ai/sessions/2026-11-11-08-lote-sparks-oraculo-144.md`.
- [x] [measured] **Linearização Trail3D** (`65a34a2`): rampa s2l em `src/vfx_trail3d.c`; texturas lineares em `src/vfx_3d.c`; teste de compose em `tests/test_draw_trail3d.c`; desktop 84/84, web 1/1, check_rules 0.
- [x] [measured] **Física Partículas 3D (step_one)** (`a6d9fd3`): `accelerate()` e `damp()` com `curve_lerp()`; `baseline_srgb.txt` atualizada; desktop 84/84, web 1/1, check_rules 0, Projectile 12/12. Detalhes: `.ai/sessions/2026-11-11-06-lote-step-one-interpolacao.md`.
- [x] [measured] **Costuras Máquinas de Estado JS** (`2ee2ae1`): `descartarEdicaoViva()`, guarda de geração em `aplicar()`; desktop 84/84, web 1/1, JS 54/54. Detalhes: `.ai/sessions/2026-11-11-05-lote-costuras-maquinas-estado.md`.
- [x] [measured] **Projectile 12/12 Paridade Godot** (`2ab6621`): 12/12 medidas em [0.85, 1.15]; Bézier adaptativo e mips Godot. Detalhes: `.ai/sessions/2026-11-11-04-lote-projectile-12-12-godot.md`.
- [x] [reported] Lotes anteriores (Projectile 10/12, Parcial, N2, P1, R1, K2, AoE a–d) consolidados em `.ai/concepts/historico-e-decisoes.md` e `.ai/sessions/`.

## 2. Próximo alvo e pendências

1. Outros prefabs residuais da Fase 6:
   - `VFX_Aura`, `VFX_Impact`, `VFX_Slash`.
2. Monitoramento de estabilidade do strip web (1/1).

## 3. Portão e regras

- Portão: `rtk err cmake --workflow --preset desktop && rtk err cmake --workflow --preset web` e `python tools/check_rules.py`.
- Anti-Burn: `Inline-First` para até 2 arquivos com spec fechada; checker estático em 1 turno; no máximo 1 reauditoria.
- `node --test tests/test_low_c.js` requer `VFX_PARSE_CHECK=build/desktop/parse_check.exe`.

## 4. Verbatim residue

<verbatim_residue>
- `cmake --build build/desktop`
- `ctest --test-dir build/desktop --output-on-failure`
- `ctest --test-dir build/web --output-on-failure`
- `python tools/check_rules.py`
- `python tests/test_git_check.py`
- `build/desktop/medir_sparks_runtime.exe 1 144 > runtime_sparks144.csv`
- `python tools/godot_ref/comparar_sparks.py tests/fixtures/godot_ref/sparks.json runtime_sparks144.csv`
- `0d3d4bb`
- `f2ff3c1`
- `19beff6`
</verbatim_residue>
