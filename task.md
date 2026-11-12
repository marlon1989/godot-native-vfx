---
workstream_id: fidelidade-godot
active_lote: sparks-paridade-6-6
terminal_state: completed
from_agent: coordinator (Antigravity)
to_agent: next-maker
updated_at: 2026-11-12
claim_policy: offer_not_claim
last_commit: f2ff3c1
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="fidelidade-godot" active_lote="sparks-paridade-6-6" terminal_state="completed" target_agent="coordinator">
Paridade visual e física completa de VFX_Sparks (VFX_Sparks01 e VFX_Sparks02) em 144 seeds canônicas concluída: 6/6 medições PASS em [0.85, 1.15] com SE <= 5%; persistência e alinhamento Gram-Schmidt dos eixos ex, ey em src/vfx_particles3d.c e src/vfx_3d.c; limiar e amortecimento de ricochete calibrados; fixture tests/fixtures/6h/baseline_srgb.txt atualizada; portão 85/85 desktop, check_rules 0 e test_git_check OK.
</handoff_baton>

## 1. Estado terminal consolidado

- [x] [measured] **Paridade 6/6 VFX_Sparks nas 144 Seeds**:
  - `VFX_Sparks01 q36`: nossa 703.31 vs Godot 707.73 -> razão **0.994** (PASS)
  - `VFX_Sparks01 q38`: nossa 678.65 vs Godot 702.51 -> razão **0.966** (PASS)
  - `VFX_Sparks01 q40`: nossa 678.27 vs Godot 720.04 -> razão **0.942** (PASS)
  - `VFX_Sparks02 q16`: nossa 48.67 vs Godot 43.03 -> razão **1.131** (PASS)
  - `VFX_Sparks02 q32`: nossa 45.18 vs Godot 45.24 -> razão **0.999** (PASS)
  - `VFX_Sparks02 q38`: nossa 394.92 vs Godot 420.56 -> razão **0.939** (PASS)
  - Arquivos: `src/vfx_particles3d.h` (eixos locais ex, ey), `src/vfx_particles3d.c` (`align_axes`, limiar/amortecimento de ricochete), `src/vfx_3d.c` (`flat_axes` direto de ex, ey), `tests/fixtures/6h/baseline_srgb.txt` (atualizado para física corrigida).
  - Portão: 85/85 testes desktop PASS, `check_rules.py` 0 violações, `test_git_check.py` OK.
- [x] [measured] **Oráculo e Comparador VFX_Sparks (144 seeds)**: fixture canônica `sparks.json` em 144 seeds com $SE \le 5\%$ em todas as 6 medições; runtime C `medir_sparks_runtime.c`; comparador `comparar_sparks.py` com tipagem estrita; 20 testes unitários em `tests/test_comparar_sparks.py`.
- [x] [measured] **Linearização Trail3D** (`65a34a2`): rampa convertida com s2l antes da emissão de vértices em `src/vfx_trail3d.c`; variantes lineares de textura com wrap repeat em `src/vfx_3d.c`; shortcut removido; teste de compose e morte do mutante em `tests/test_draw_trail3d.c`; desktop 84/84, web 1/1, check_rules 0.
- [x] [measured] **Física Partículas 3D (step_one)** (`a6d9fd3`): `accelerate()` e `damp()` amostram curvas via `curve_lerp()`; `test_curvas_radial_damping` em 1/64; `baseline_srgb.txt` atualizada; desktop 84/84, web 1/1, check_rules 0, Projectile 12/12. Detalhes: `.ai/sessions/2026-11-11-06-lote-step-one-interpolacao.md`.
- [x] [measured] **Costuras Máquinas de Estado JS** (`2ee2ae1`): `descartarEdicaoViva()`, guarda de geração em `aplicar()`, seleção de gradiente corrigida; `test_abertura.js` em 460L; desktop 84/84, web 1/1, JS 54/54, check_rules 0. Detalhes: `.ai/sessions/2026-11-11-05-lote-costuras-maquinas-estado.md`.
- [x] [measured] **Projectile 12/12 Paridade Godot** (`2ab6621`): 12/12 medidas em `[0,85, 1,15]`; amostragem Bézier adaptativa, mips canônicos, `vfx_texture_linear.c` extraído; desktop 84/84, web 1/1, check_rules 0. Detalhes: `.ai/sessions/2026-11-11-04-lote-projectile-12-12-godot.md`.
- [x] [reported] Lotes anteriores (Projectile 10/12 `3825587`, Parcial `2a01192`, N2 `bf957f1`, P1 `267842c`, R1 `d1fc964`, K2 `e174ff8`, AoE a–d) consolidados em `.ai/concepts/historico-e-decisoes.md` e `.ai/sessions/`.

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
- Paridade 6/6 VFX_Sparks (144 seeds):
  - VFX_Sparks01 q36: nossa 703.31, Godot 707.73 (SE 4.716%), razao 0.994 (PASS)
  - VFX_Sparks01 q38: nossa 678.65, Godot 702.51 (SE 4.827%), razao 0.966 (PASS)
  - VFX_Sparks01 q40: nossa 678.27, Godot 720.04 (SE 4.942%), razao 0.942 (PASS)
  - VFX_Sparks02 q16: nossa 48.67, Godot 43.03 (SE 2.366%), razao 1.131 (PASS)
  - VFX_Sparks02 q32: nossa 45.18, Godot 45.24 (SE 1.938%), razao 0.999 (PASS)
  - VFX_Sparks02 q38: nossa 394.92, Godot 420.56 (SE 2.855%), razao 0.939 (PASS)
- Portão: CMake desktop 85/85 PASS, python tools/check_rules.py 0 violações, python tests/test_git_check.py OK.
</verbatim_residue>
