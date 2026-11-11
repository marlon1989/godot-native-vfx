---
abstract: "Projectile (2a01192): paridade sobe de 4/12 para 6/12 medidas em [0,85, 1,15] (cull back, turbulencia, esfera, billboard)."
summary: "Fable 5.2 (commit 2a01192): cull back no padrao, turbulencia com curva Godot, raio de esfera linear. Impact01 q15 caiu de 10,7x para 0,963 (PASS); Impact02 q8 caiu de 5,4x para 1,101 (PASS). Portao: desktop 83/83, web 1/1, check_rules 0."
keep_tokens: "2a01192, Projectile, 6/12, test_turbulencia3d, baseline_srgb, 83/83"
---

# Sessão 2026-11-11-02 — Lote Projectile, paridade parcial com Godot

- `rota: c / oraculo` — Claude Fable 5.2 (high), commit `2a01192`.
- Mudanças em `src/vfx_particles3d.c`, `src/vfx_3d.c`, `src/vfx_material3d.c`, `web/godot_import.js`:
  1. Material padrão segue `material.cull` (padrão `back`), como `StandardMaterial3D` do Godot.
  2. `lifetime_randomness` lido de `ParticleProcessMaterial`, não do nó GPUParticles3D.
  3. Emissão esférica: $r = \text{radius} \cdot u$ (linear, sem raiz cúbica).
  4. Turbulência mistura velocidade: $v = \text{mix}(v, n \cdot |v| \cdot (1 + (1 - i) \cdot 0,2), i)$, com frequência do ruído pela curva do Godot.
  5. Billboard facing usa eixos $x$ e $y$ da câmera, não o $y$ do mundo.
- Adicionado teste `tests/test_turbulencia3d.c` (97L) que entra automaticamente no CTest.
- `tests/fixtures/6h/baseline_srgb.txt` regravada em 7 linhas e aprovada.

## Medição 96 Seeds (tools/godot_ref/comparar_projectile.py)

De 4/12 para 6/12 dentro de `[0,85, 1,15]`:
- `vfx_Projectile01_Impact`: q3=0,755 (FAIL), q8=0,840 (FAIL, na trave), q15=0,963 (PASS, era 10,7x!).
- `vfx_Projectile01_Muzzle`: q3=0,980 (PASS), q8=0,825 (FAIL), q15=0,932 (PASS).
- `vfx_Projectile02_Impact`: q3=0,612 (FAIL), q8=1,101 (PASS, era 5,4x!), q15=1,944 (FAIL, era 25x!).
- `vfx_Projectile02_Muzzle`: q3=1,015 (PASS), q8=0,999 (PASS), q15=0,780 (FAIL).

## Portão pós-commit

- [measured] `cmake --workflow --preset desktop`: 83/83 testes passaram (100%), exit 0.
- [measured] `cmake --workflow --preset web`: 1/1 teste passou (`wasm_paridade`), exit 0.
- [measured] `python tools/check_rules.py`: 0 violações, 0 exceções usadas, exit 0.

## Pendências abertas

1. Ordem de desenho em empate de prioridade.
2. Referência S4 com seed igual em todos os filhos.
3. Fechar as 6 medidas restantes (Impact01 q3/q8, Muzzle01 q8, Impact02 q3/q15, Muzzle02 q15).
