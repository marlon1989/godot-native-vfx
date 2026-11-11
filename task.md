---
workstream_id: fidelidade-godot
active_lote: sparks-oraculo-144
terminal_state: completed
from_agent: coordinator (Antigravity)
to_agent: next-maker
updated_at: 2026-11-11
claim_policy: offer_not_claim
last_commit: 0d3d4bb
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="fidelidade-godot" active_lote="sparks-oraculo-144" terminal_state="completed" target_agent="coordinator">
Oráculo oficial e comparador de VFX_Sparks em 144 seeds concluído: fixture tests/fixtures/godot_ref/sparks.json com 6 medições (SE <= 5%, 0 vazias), executável tools/godot_ref/medir_sparks_runtime.c, comparador tools/godot_ref/comparar_sparks.py, 20 testes em tests/test_comparar_sparks.py; auditoria Checker (GPT-5.6 Sol) corrigida e aprovada; portão 85/85 desktop, 1/1 web, check_rules 0 e test_git_check OK.
</handoff_baton>

## 1. Estado terminal consolidado

- [x] [measured] **Oráculo e Comparador VFX_Sparks (144 seeds)**: fixture canônica `sparks.json` em 144 seeds com $SE \le 5\%$ em todas as 6 medições (Sparks01 q36/38/40, Sparks02 q16/32/38); runtime C `medir_sparks_runtime.c`; comparador `comparar_sparks.py` com tipagem estrita; 20 testes unitários em `tests/test_comparar_sparks.py`; portão desktop 85/85, web 1/1, check_rules 0.
- [x] [measured] **Linearização Trail3D** (`65a34a2`): rampa convertida com s2l antes da emissão de vértices em `src/vfx_trail3d.c`; variantes lineares de textura com wrap repeat em `src/vfx_3d.c`; shortcut removido; teste de compose e morte do mutante em `tests/test_draw_trail3d.c`; desktop 84/84, web 1/1, check_rules 0.
- [x] [measured] **Física Partículas 3D (step_one)** (`a6d9fd3`): `accelerate()` e `damp()` amostram curvas via `curve_lerp()`; `test_curvas_radial_damping` em 1/64; `baseline_srgb.txt` atualizada; desktop 84/84, web 1/1, check_rules 0, Projectile 12/12. Detalhes: `.ai/sessions/2026-11-11-06-lote-step-one-interpolacao.md`.
- [x] [measured] **Costuras Máquinas de Estado JS** (`2ee2ae1`): `descartarEdicaoViva()`, guarda de geração em `aplicar()`, seleção de gradiente corrigida; `test_abertura.js` em 460L; desktop 84/84, web 1/1, JS 54/54, check_rules 0. Detalhes: `.ai/sessions/2026-11-11-05-lote-costuras-maquinas-estado.md`.
- [x] [measured] **Projectile 12/12 Paridade Godot** (`2ab6621`): 12/12 medidas em `[0,85, 1,15]`; amostragem Bézier adaptativa, mips canônicos, `vfx_texture_linear.c` extraído; desktop 84/84, web 1/1, check_rules 0. Detalhes: `.ai/sessions/2026-11-11-04-lote-projectile-12-12-godot.md`.
- [x] [reported] Lotes anteriores (Projectile 10/12 `3825587`, Parcial `2a01192`, N2 `bf957f1`, P1 `267842c`, R1 `d1fc964`, K2 `e174ff8`, AoE a–d) consolidados em `.ai/concepts/historico-e-decisoes.md` e `.ai/sessions/`.

## 2. Próximo alvo e pendências

1. Workstream `fidelidade-godot` (Sparks):
   - O harness de comparação acusou déficit sistemático no runtime em relação ao Godot 4.7.2:
     - `VFX_Sparks01`: razões 0,57 a 0,66 (emissão contínua compactada na origem).
     - `VFX_Sparks02`: razão 0,17 em q38 (2º burst abre menos/mais tarde que no Godot).
   - Próximo passo recomendado: calibrar dinâmica/física de partículas e ricochete de `VFX_Sparks` para trazer as razões para `[0,85, 1,15]`.
2. Outros prefabs residuais da Fase 6:
   - `VFX_Aura`, `VFX_Impact`, `VFX_Slash`.

## 3. Portão e regras

- Portão: `rtk err cmake --workflow --preset desktop && rtk err cmake --workflow --preset web` e `python tools/check_rules.py`.
- Anti-Burn: `Inline-First` para até 2 arquivos com spec fechada; checker estático em 1 turno; no máximo 1 reauditoria.
- `node --test tests/test_low_c.js` requer `VFX_PARSE_CHECK=build/desktop/parse_check.exe`.

## 4. Verbatim residue

<verbatim_residue>
- Sparks Oráculo e Comparador: [measured] CMake desktop 85/85, web 1/1, python tools/check_rules.py 0 violações, tests/test_git_check.py OK.
- Razões runtime Sparks 144 seeds: Sparks01 q36 0,658, q38 0,569, q40 0,590; Sparks02 q16 0,561, q32 0,829, q38 0,172.
- Comandos: `cmake --build build/desktop`; `ctest --test-dir build/desktop --output-on-failure`; `ctest --test-dir build/web --output-on-failure`; `python tools/check_rules.py`; `build/desktop/medir_sparks_runtime.exe 1 144 > runtime_sparks144.csv`; `python tools/godot_ref/comparar_sparks.py tests/fixtures/godot_ref/sparks.json runtime_sparks144.csv`.
</verbatim_residue>
