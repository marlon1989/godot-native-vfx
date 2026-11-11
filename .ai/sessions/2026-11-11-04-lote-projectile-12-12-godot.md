---
abstract: "Projectile (2ab6621): paridade atinge 12/12 medidas em [0,85, 1,15] (amostragem Bézier de curvas e mips canônicos do Godot)."
summary: "GPT-6.1 Sol high (commit 2ab6621): web/godot_import.js preserva picos de escala com amostragem refinada de Bézier (Impact02 q3 salta de 0,747 para 0,897); src/vfx_texture_linear.c lê mips do Godot (.mips) com exportar_mips.gd (Muzzle02 q15 vai a 1,004); src/vfx_3d.c cai de 492 para 409 linhas. 12/12 medidas PASS. Portão: desktop 84/84, web 1/1, check_rules 0."
keep_tokens: "2ab6621, Projectile, 12/12, amostragem_escala, Flare02.mips, vfx_texture_linear, 84/84"
---

# Sessão 2026-11-11-04 — Lote Projectile, 12/12 paridade com Godot 4.7.2

- `rota: c / oraculo` — GPT-6.1 Sol high (diagnóstico e implementação no Codex), commit `2ab6621`.
- Mudanças em `web/godot_import.js`, `src/vfx_texture_linear.c`, `src/vfx_3d.c`, `src/vfx_3d.h`, `sprites/demo/Textures/Flare02.png.mips`, `tools/godot_ref/exportar_mips.gd`, `tests/test_godot_arquivos.js`, fixtures `tests/fixtures/6g`:
  1. **Amostragem refinada de curvas de escala (`web/godot_import.js`):** `amostrarEscala` e `refinarEscala` preservam os nós da curva Bézier e inserem amostras onde o desvio linear é máximo, capturando o pico inicial do `CurveTexture` que a grade uniforme perdia. Eleva `Projectile02_Impact` q3 de 0,747 para 0,897 (PASS).
  2. **Mipmaps canônicos do Godot (`src/vfx_texture_linear.c`):** suporte ao carregamento de arquivos `.mips` com a cadeia exata exportada pelo `resource_importer_texture.cpp` do Godot. O script `tools/godot_ref/exportar_mips.gd` gera o fixture para `Flare02.png`. Eleva `Projectile02_Muzzle` q15 de 0,787 para 1,004 (PASS).
  3. **Alívio em `src/vfx_3d.c`:** transferência da rotina de mipmaps e linearização para `src/vfx_texture_linear.c` (+143L), reduzindo `src/vfx_3d.c` de 492 para 409 linhas.
  4. Adicionado teste em `tests/test_godot_arquivos.js` cobrindo a preservação do pico de escala no `Impact02`.
  5. Fixtures `tests/fixtures/6g` regeneradas e sincronizadas.

## Medição 96 Seeds (tools/godot_ref/comparar_projectile.py)

**12/12 PASS (100% de conformidade com Godot 4.7.2 em [0,85, 1,15]):**
- `vfx_Projectile01_Impact`: q3=0,959 (PASS), q8=0,962 (PASS), q15=0,990 (PASS).
- `vfx_Projectile01_Muzzle`: q3=0,998 (PASS), q8=0,876 (PASS), q15=0,984 (PASS).
- `vfx_Projectile02_Impact`: q3=0,897 (PASS, era 0,747!), q8=0,932 (PASS), q15=0,987 (PASS).
- `vfx_Projectile02_Muzzle`: q3=1,018 (PASS), q8=0,994 (PASS), q15=1,004 (PASS, era 0,787!).

## Portão pós-commit

- [measured] `cmake --workflow --preset desktop`: 84/84 testes passaram (100%), exit 0.
- [measured] `cmake --workflow --preset web`: 1/1 teste passou (`wasm_paridade`), exit 0.
- [measured] `python tools/check_rules.py`: 0 violações, 0 exceções usadas, exit 0.
- [measured] `sizeof(VfxEffect)`: 216.880 bytes (teto 217.100 bytes).

## Pendências abertas

1. Paridade de Projectile concluída integralmente (12/12).
2. Pendências sem lote obrigatório:
   - `strip`: 0 falhas em ~410 rodadas; S2 aguarda evidência.
   - `M1-c` não isola refazer; `abrir()` superada ainda chama `vfx_load_json` com efeito mais novo; `limparHistorico` zera globais de `edicao_viva.js`; `web/gradiente.js:84` decrementa `sel`.
   - `step_one` usa amostra mais próxima em `accelerate`/`damp`.
   - `trail3d` sem linearização; barra da timeline cortada em `end`; `graphify-out` desatualizado.
