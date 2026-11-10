---
abstract: "S4: referencia dos quatro prefabs Projectile em 96 seeds gerada e validada; comparador e harness integrados ao CTest."
summary: "96 seeds Godot 4.7.2 (100000k+7), prefabs Projectile01/02 Impact/Muzzle q3/8/15: SE <= 5% em todas as 12 medidas. Fixture projectile.json gerada; comparar_projectile.py e medir_projectile_runtime.c criados; test_comparar_projectile.py 13/13 OK. Portao desktop 82/82, web 1/1, check_rules 0."
keep_tokens: "S4, Projectile, 96 seeds, projectile.json, comparar_projectile, medir_projectile_runtime, test_comparar_projectile, 82/82"
---

# Sessao 2026-11-10-06: lote S4, medicao e referencia dos prefabs Projectile

## Contrato e revisao

- `rota: oraculo`. Fechamento: executado inline em Gemini 3.8 Flash (High) para portao e verificacao sem consumo de cota nobre.
- Contrato: Godot 4.7.2, 640x360, 60 fps, q3/8/15, prefabs `vfx_Projectile01_Impact`, `vfx_Projectile01_Muzzle`, `vfx_Projectile02_Impact`, `vfx_Projectile02_Muzzle`. Mascara luma >= 60 (`299R+587G+114B >= 84912`).
- A amostra inicial de 48 seeds falhou no SE de Impact01 q15 (5,274%) e Impact02 q8 (5,744%). O usuario aprovou a extensao para 96 seeds (`100000k+7`, k=1..96). Com 96 seeds, todas as 12 medidas atingiram SE <= 5% (maximo 4,169% em Impact02 q8).
- Fixture independente gerada em `tests/fixtures/godot_ref/projectile.json`.

## Diagnostico do runtime atual

- Harness `tools/godot_ref/medir_projectile_runtime.c` (executavel `medir_projectile_runtime`) e script `tools/godot_ref/comparar_projectile.py`.
- Na arvore S4 sem mudancas em `src/`, o comparador sai com exit 1 (8/12 medidas fora de `[0,85, 1,15]`). Razoes q3/8/15:
  - Impact01: 2,290 / 1,839 / 10,742
  - Muzzle01: 0,841 / 0,746 / 1,052
  - Impact02: 4,928 / 5,407 / 25,053
  - Muzzle02: 0,909 / 0,945 / 0,929
- A correcao de paridade do runtime e objeto de lote posterior; o comparador permanece como ferramenta de diagnostico fora do CTest.

## Teste e portao

- `tests/test_comparar_projectile.py` (13 casos) adicionado ao CTest (`comparar_projectile`): valida metadados, integridade do JSON, duplicatas, SE maximo, limites de razao e rejeicao de area > 230400 (640x360).
- [measured] `python tests/test_comparar_projectile.py`: Ran 13 tests, OK (exit 0).
- [measured] `cmake --workflow --preset desktop`: 82/82 testes passaram (100%), exit 0.
- [measured] `cmake --workflow --preset web`: 1/1 teste passou (`wasm_paridade`), exit 0.
- [measured] `python tools/check_rules.py`: 0 violacoes, 0 excecoes usadas.
