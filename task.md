---
workstream_id: pipeline-linear
active_lote: null
terminal_state: completed
from_agent: coordinator (Antigravity)
to_agent: next-maker
updated_at: 2026-11-11
claim_policy: offer_not_claim
last_commit: 65a34a2
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="pipeline-linear" active_lote="trail3d-linear" terminal_state="completed" target_agent="coordinator">
Linearização de trail3d concluída (commit 65a34a2): emissão em linear via s2l_byte em src/vfx_trail3d.c, variantes lineares de textura em src/vfx_3d.c, teste de render e compose em tests/test_draw_trail3d.c; portão 84/84 desktop, 1/1 web, check_rules 0 e test_git_check OK.
</handoff_baton>

## 1. Estado terminal consolidado

- [x] [measured] **Linearização Trail3D** (`65a34a2`): rampa convertida com s2l antes da emissão de vértices em `src/vfx_trail3d.c`; variantes lineares de textura com wrap repeat em `src/vfx_3d.c`; shortcut removido; teste de compose e morte do mutante em `tests/test_draw_trail3d.c`; desktop 84/84, web 1/1, check_rules 0.
- [x] [measured] **Física Partículas 3D (step_one)** (`a6d9fd3`): `accelerate()` e `damp()` amostram curvas via `curve_lerp()`; `test_curvas_radial_damping` em 1/64; `baseline_srgb.txt` atualizada; desktop 84/84, web 1/1, check_rules 0, Projectile 12/12. Detalhes: `.ai/sessions/2026-11-11-06-lote-step-one-interpolacao.md`.
- [x] [measured] **Costuras Máquinas de Estado JS** (`2ee2ae1`): `descartarEdicaoViva()`, guarda de geração em `aplicar()`, seleção de gradiente corrigida; `test_abertura.js` em 460L; desktop 84/84, web 1/1, JS 54/54, check_rules 0. Detalhes: `.ai/sessions/2026-11-11-05-lote-costuras-maquinas-estado.md`.
- [x] [measured] **Projectile 12/12 Paridade Godot** (`2ab6621`): 12/12 medidas em `[0,85, 1,15]`; amostragem Bézier adaptativa, mips canônicos, `vfx_texture_linear.c` extraído; desktop 84/84, web 1/1, check_rules 0. Detalhes: `.ai/sessions/2026-11-11-04-lote-projectile-12-12-godot.md`.
- [x] [reported] Lotes anteriores (Projectile 10/12 `3825587`, Parcial `2a01192`, N2 `bf957f1`, P1 `267842c`, R1 `d1fc964`, K2 `e174ff8`, AoE a–d) consolidados em `.ai/concepts/historico-e-decisoes.md` e `.ai/sessions/`.

## 2. Próximo alvo e pendências

1. Workstreams `fidelidade-godot`, `pipeline-linear`, `costuras-maquinas-estado` e física `step_one` concluídas com 100% das métricas e regras verdes.
2. Próximos candidatos residuais:
   - [x] [measured] **Barra da timeline em end:** inspeção visual concluída via browser subagent; barras com `end` respeitam a régua com alinhamento exato de pixel (ex: `end=6` em `162.89px`) e sem overflow de layout.
   - [x] [measured] **Linearização trail3d:** rampa e textura operando em espaço linear com compose pós-draw validado no portão.
   - [x] [measured] **Grafo de conhecimento (`graphify`):** índice `graphify-out/` atualizado a partir do commit `c4d401d` (2.837 nós, 7.801 arestas, 154 comunidades, 0 tokens).
   - [x] [measured] **Estabilidade do strip:** 0 falhas em >440 rodadas acumuladas (incluindo bateria de 31 testes hoje com 15 instâncias concorrentes na GPU); diagnóstico ativo em `tests/test_strip.c`, sem reprodução de divergência.

## 3. Portão e regras

- Portão: `rtk err cmake --workflow --preset desktop && rtk err cmake --workflow --preset web` e `python tools/check_rules.py`.
- Anti-Burn: `Inline-First` para até 2 arquivos com spec fechada; checker estático em 1 turno; no máximo 1 reauditoria.
- `node --test tests/test_low_c.js` requer `VFX_PARSE_CHECK=build/desktop/parse_check.exe`.

## 4. Verbatim residue

<verbatim_residue>
- Física step_one a6d9fd3: [measured] CMake desktop 84/84, web 1/1, python tools/check_rules.py 0 violações, Projectile 12/12 em [0,85, 1,15]. Todos exit 0.
- Costuras JS 2ee2ae1: [measured] node --test tests/test_abertura.js tests/test_edicao_viva.js tests/test_gestos.js tests/test_historico.js (54/54), CMake desktop 84/84, web 1/1, python tools/check_rules.py 0 violações. Todos exit 0.
- Comandos: `cmake --build build/desktop`; `ctest --test-dir build/desktop --output-on-failure`; `ctest --test-dir build/web --output-on-failure`; `python tools/check_rules.py`; `build/desktop/medir_projectile_runtime.exe 1 96 > runtime96.csv`; `python tools/godot_ref/comparar_projectile.py tests/fixtures/godot_ref/projectile.json runtime96.csv`.
</verbatim_residue>
