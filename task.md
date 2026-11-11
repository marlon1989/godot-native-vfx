---
workstream_id: fisica-particulas
active_lote: null
terminal_state: completed
from_agent: coordinator (Antigravity)
to_agent: next-maker
updated_at: 2026-11-11
claim_policy: offer_not_claim
last_commit: a6d9fd3
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="fisica-particulas" active_lote="step-one" terminal_state="completed" target_agent="coordinator">
Física de partículas 3D concluída (commit a6d9fd3): accelerate() e damp() com curve_lerp suave contínua em src/vfx_particles3d.c; test_curvas_radial_damping atualizado para 1/64; baseline_srgb.txt atualizada para AoE01/AoE02; portão 84/84 desktop, 1/1 web, 12/12 Godot e check_rules 0. Detalhes em .ai/sessions/2026-11-11-06-lote-step-one-interpolacao.md.
</handoff_baton>

## 1. Estado terminal consolidado

- [x] [measured] **Física Partículas 3D (step_one)** (`a6d9fd3`): `accelerate()` e `damp()` amostram curvas via `curve_lerp()`; `step_one` calcula índice contínuo; `test_curvas_radial_damping` asserta `1/64`; `baseline_srgb.txt` atualizada; desktop 84/84, web 1/1, check_rules 0, Projectile 12/12. Evidência: `.ai/sessions/2026-11-11-06-lote-step-one-interpolacao.md`.
- [x] [measured] **Costuras Máquinas de Estado JS** (`2ee2ae1`): `descartarEdicaoViva()` exportado e `limparHistorico()` desacoplado; guarda de geração após carregar shaders em `aplicar()`; `apagarParadaGradiente` decrementa `sel` condicionalmente; `M1-c` isolado (`M1-c1`/`c2`); `test_abertura.js` podado para 460L; desktop 84/84, web 1/1, JS 54/54, check_rules 0. Evidência: `.ai/sessions/2026-11-11-05-lote-costuras-maquinas-estado.md`.
- [x] [measured] **Projectile 12/12 Paridade Godot** (`2ab6621`): 12/12 medidas em `[0,85, 1,15]` (Impact02 q3=0,897, Muzzle02 q15=1,004); amostragem Bézier adaptativa em `godot_import.js`, mips canônicos (`Flare02.png.mips`), `vfx_3d.c` aliviado de 492 para 409 linhas; desktop 84/84, web 1/1, check_rules 0. Evidência: `.ai/sessions/2026-11-11-04-lote-projectile-12-12-godot.md`.
- [x] [measured] **Projectile Desempate & Seed Fixa** (`3825587`): 10/12 medidas em `[0,85, 1,15]`; Projectile01 6/6 perfeito; order_of alfa Godot, seed fixa por camada, sizeof empacotado 216.880B; desktop 84/84, web 1/1, check_rules 0. Evidência: `.ai/sessions/2026-11-11-03-lote-projectile-seed-desempate.md`.
- [x] [measured] **Projectile Parcial** (`2a01192`): 6/12 medidas em `[0,85, 1,15]`; cull back, turbulência Godot, esfera linear e billboard facing; desktop 83/83, web 1/1, check_rules 0. Evidência: `.ai/sessions/2026-11-11-02-lote-projectile-paridade-parcial.md`.
- [x] [measured] **N2** (`bf957f1`, ajuste `ac2b090`): fechamento enfileirado descarta edição viva de outro documento; geração superada preserva `emAbertura`; desfazer explícito recebe o documento anterior. Evidência: `.ai/sessions/2026-11-10-07-lote-n2-historico-abertura.md`.
- [x] [measured] **P1** (`267842c`): sliders e uniforms recusam eventos defasados por índice/camada; uniforms também conferem o shader capturado. Evidência: `.ai/sessions/2026-11-10-08-lote-p1-painel-defasado.md`.
- [x] [measured] **R1** (`d1fc964`): harness de fila extraído para `tests/harness_fila.js`; testes ficaram abaixo de 500 linhas. Evidência: `.ai/sessions/2026-11-10-09-lote-r1-harness-fila.md`.
- [x] [measured] **K2** (`e174ff8`, registro `89ec838`): LOWs redundantes removidos de `test_linear_hdr.c`; suíte linear mata os quatro mutantes; acumulação de Inf documentada. Evidência: `.ai/sessions/2026-11-10-10-lote-k2-lows-linear-hdr.md`.
- [x] [reported] Lotes anteriores, fidelidade AoE e S4 estão fechados; histórico completo em `.ai/concepts/historico-e-decisoes.md` e `.ai/sessions/`.

## 2. Próximo alvo e pendências

1. Workstreams `fidelidade-godot`, `costuras-maquinas-estado` e física `step_one` concluídas com 100% das métricas e regras verdes.
2. Próximos candidatos residuais:
   - `trail3d`: linearização do pipeline de rastro.
   - `strip`: monitoramento de estabilidade (0 falhas em ~410 rodadas; S2 aguarda evidência).
   - Barra da timeline cortada em `end`.
   - `graphify-out` desatualizado.

## 3. Portão e regras

- Portão: `rtk err cmake --workflow --preset desktop && rtk err cmake --workflow --preset web` e `python tools/check_rules.py`.
- Anti-Burn: `Inline-First` para até 2 arquivos com spec fechada; checker estático em 1 turno; no máximo 1 reauditoria.
- `node --test tests/test_low_c.js` requer `VFX_PARSE_CHECK=build/desktop/parse_check.exe`.

## 4. Verbatim residue

<verbatim_residue>
- Física step_one a6d9fd3: [measured] CMake desktop 84/84, web 1/1, python tools/check_rules.py 0 violações, Projectile 12/12 em [0,85, 1,15]. Todos exit 0.
- Costuras JS 2ee2ae1: [measured] node --test tests/test_abertura.js tests/test_edicao_viva.js tests/test_gestos.js tests/test_historico.js (54/54), CMake desktop 84/84, web 1/1, python tools/check_rules.py 0 violações. Todos exit 0.
- Projectile 12/12 2ab6621: [measured] 12/12 em [0,85, 1,15], CMake desktop 84/84, web 1/1, python tools/check_rules.py 0 violações. Todos exit 0.
- Comandos: `cmake --build build/desktop`; `ctest --test-dir build/desktop -R "glow_levels|linear_parse|seed3d|draw3d" --output-on-failure`; `build/desktop/medir_projectile_runtime.exe 1 96`; `python tools/godot_ref/comparar_projectile.py tests/fixtures/godot_ref/projectile.json runtime96.csv`; `ctest --test-dir build/desktop --output-on-failure`; `ctest --test-dir build/web --output-on-failure`; `python tools/check_rules.py`.
- Projectile 10/12 3825587: [measured] 10/12 em [0,85, 1,15], CMake desktop 84/84, web 1/1, python tools/check_rules.py 0 violações. Todos exit 0.
- Projectile parcial 2a01192: [measured] 6/12 em [0,85, 1,15], CMake desktop 83/83, web 1/1, python tools/check_rules.py 0 violações. Todos exit 0.
- K2: [measured] mutantes M1-M4 de `vfx_material3d.c` mortos pela suíte linear (M1/M3 só por `linear_color`), CMake desktop 82/82, web 1/1, `python tools/check_rules.py` 0 violações. Todos exit 0.
</verbatim_residue>
