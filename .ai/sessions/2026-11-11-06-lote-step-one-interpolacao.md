---
abstract: "Física de partículas 3D (a6d9fd3): interpolação linear suave contínua em accelerate() e damp() via curve_lerp, eliminando degraus de força."
summary: "GPT-5.6 Sol high autônomo (commit a6d9fd3): src/vfx_particles3d.c atualiza accelerate e damp para usar curve_lerp com float x; step_one mapeia x fracionário; curve_at órfã removida. tests/test_particles3d.c atualizado para checar 1/64 no quadro 1. Fixture tests/fixtures/6h/baseline_srgb.txt atualizada para AoE01/AoE02 sob a nova dinâmica. Portão: desktop 84/84, web 1/1, check_rules 0, projectile 12/12 e aoe pass."
keep_tokens: "a6d9fd3, step_one, accelerate, damp, curve_lerp, 1/64, baseline_srgb, AoE01, AoE02, 84/84"
---

# Sessão 2026-11-11-06 — Lote Step One Interpolação Suave

- `rota: c / sol` — GPT-5.6 Sol high via `codex exec` autônomo (Antigravity -> Codex IPC em subprocesso), commit `a6d9fd3`.
- Mudanças em `src/vfx_particles3d.c`, `tests/test_particles3d.c`, `tests/fixtures/6h/baseline_srgb.txt`:
  1. **Interpolação contínua de forças (`src/vfx_particles3d.c`):**
     - `accelerate()` e `damp()` agora recebem `float x` em vez de `int k` e amostram as curvas de aceleração radial e amortecimento com `curve_lerp()`, alinhando a simulação em CPU com o filtro linear que a GPU do Godot 4.7.2 aplica em `CurveTexture`.
     - `step_one()` calcula o índice fracionário normalizado com clamp em `[0, VFX_CURVE_SAMPLES - 1]`.
     - `curve_at()` órfã foi removida, mantendo zero avisos com `-Werror`.
  2. **Testes Unitários (`tests/test_particles3d.c`):**
     - `test_curvas_radial_damping` atualizado: em `life` 64 e idade 1, a interpolação linear em `[[0,0],[1,1]]` avalia exatamente $1/64$ ($0,015625$), assertando `|v| = 1/64` e `v.x = 10 - 1/64`.
  3. **Linha de Base sRGB (`tests/fixtures/6h/baseline_srgb.txt`):**
     - Com a física de forças contínua, as partículas de `AoE01` e `AoE02` tiveram suas trajetórias suavizadas; tiras PNG regravadas na linha de base (`import_Prefabs_AoE01.json` para 1300922 bytes `88a841648f6bc62e`, `import_Prefabs_AoE02.json` para 1343084 bytes `cfdb21077627ed65`).
     - Os 11 outros efeitos (incluindo todos os Projectiles e Sparks) permaneceram 100% idênticos no bit.

## Portão pós-commit

- [measured] `ctest --test-dir build/desktop`: 84/84 testes passaram (100%), exit 0.
- [measured] `ctest --test-dir build/web`: 1/1 teste passou (`wasm_paridade`), exit 0.
- [measured] `python tools/check_rules.py`: 0 violações, 0 exceções usadas, exit 0.
- [measured] `python tools/godot_ref/comparar_projectile.py`: 12/12 PASS em 96 seeds (100% em `[0,85, 1,15]`).
- [measured] `comparar_aoe`: PASS, exit 0.

## Pendências abertas

1. Backlog residual não crítico:
   - `trail3d`: linearização do pipeline de rastro (opcional).
   - `strip`: estabilidade comprovada (0 falhas em >410 rodadas).
   - Barra da timeline cortada em `end` (inspeção visual).
   - `graphify-out` desatualizado.
