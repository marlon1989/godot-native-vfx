---
abstract: "Projectile (3825587): paridade sobe de 6/12 para 10/12 medidas em [0,85, 1,15] (ordem alfa Godot, seed fixa por camada, sizeof empacotado)."
summary: "Claude Fable 5.2 + GPT-6.1 Sol (commit 3825587): order_of segue priority -> distancia -> LIFO do JSON; seed fixa por camada em vfx_json3d.c e vfx.c. Compactacao de VfxParticles3d reduz sizeof(VfxEffect) para 216.880B (teto 217.100B). Projectile01 gabaritou 6/6 PASS; total 10/12 PASS. Portao: desktop 84/84, web 1/1, check_rules 0."
keep_tokens: "3825587, Projectile, 10/12, test_seed3d, sizeof, 216880, baseline_srgb, 84/84"
---

# Sessão 2026-11-11-03 — Lote Projectile, desempate alfa e seed fixa por camada

- `rota: c / oraculo` — Claude Fable 5.2 (investigação e desempate) + GPT-6.1 Sol high (layout da struct, CMake, harness 96 seeds e portão), commit `3825587`.
- Mudanças em `src/vfx_3d.c`, `src/vfx.h`, `src/vfx.c`, `src/vfx_json3d.c`, `tests/test_draw3d.c`, `tests/test_seed3d.c`, `PLANO_VFX.md`, `tests/fixtures/6h/baseline_srgb.txt`:
  1. **Ordem de desenho alfa (`src/vfx_3d.c`):** segue `renderer_scene_cull.cpp` do Godot: `priority` crescente $\rightarrow$ distância ao quadrado da câmera à origem do nó (mais longe primeiro) $\rightarrow$ ordem LIFO de criação das camadas no JSON.
  2. **Seed fixa por camada (`src/vfx_json3d.c`, `src/vfx.c`):** suporte ao campo `"seed"` em `particles3d` (equivalente ao `use_fixed_seed` + `seed` do `GPUParticles3D`).
  3. **Empacotamento de struct (`src/vfx.h`):** campos `billboard`, `blend` e `cull` convertidos para `unsigned char` e agrupados com `has_seed`. `sizeof(VfxEffect)` caiu de 217.264 B para **216.880 B** (220 B abaixo do teto de 217.100 B).
  4. Adicionado teste `tests/test_seed3d.c` (71L) validando determinismo e isolamento de seed entre camadas.
  5. `tests/fixtures/6h/baseline_srgb.txt` regravada em 6 linhas afetadas pela nova ordem alfa e aprovada no portão.

## Medição 96 Seeds (tools/godot_ref/comparar_projectile.py)

De 6/12 para **10/12 PASS** dentro de `[0,85, 1,15]`:
- `vfx_Projectile01_Impact`: q3=0,905 (PASS), q8=0,967 (PASS), q15=0,996 (PASS). **(3/3 PASS)**
- `vfx_Projectile01_Muzzle`: q3=0,986 (PASS), q8=0,867 (PASS), q15=0,940 (PASS). **(3/3 PASS)**
- `vfx_Projectile02_Impact`: q3=0,747 (FAIL, nossa 286,70 vs Godot 383,75), q8=0,951 (PASS), q15=0,994 (PASS). **(2/3 PASS)**
- `vfx_Projectile02_Muzzle`: q3=1,017 (PASS), q8=0,997 (PASS), q15=0,787 (FAIL, nossa 12,80 vs Godot 16,27). **(2/3 PASS)**

## Portão pós-commit

- [measured] `cmake --workflow --preset desktop`: 84/84 testes passaram (100%), exit 0.
- [measured] `cmake --workflow --preset web`: 1/1 teste passou (`wasm_paridade`), exit 0.
- [measured] `python tools/check_rules.py`: 0 violações, 0 exceções usadas, exit 0.

## Pendências abertas

1. Fechar as 2 medidas restantes do Projectile02:
   - `Projectile02_Impact` q3 (0,747): verificar taxa de emissão inicial / dispersão no nascimento.
   - `Projectile02_Muzzle` q15 (0,787): verificar cauda de vida e fade alfa no fim da vida (diferença residual de ~3,5 px).
