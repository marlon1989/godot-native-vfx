---
abstract: "Implementação do runtime C99 e comparador estrito para o envelope tardio dos Impactos em 144 seeds."
summary: "Runtime C99 medir_projectile_impact_late_runtime.c e comparador comparar_projectile_impact_late.py implementados e integrados ao CTest (87/87 desktop, 1/1 web). Medição real de 144 seeds (100000k+7) alcançou paridade 6/6 imediata contra o Godot 4.7.2 com razões entre 0.964 e 1.004 (desvio <= 3.6%). Suíte de 24 testes unitários e mutantes de fronteira (0.85->0.86) e semente mortos. Regras de código 0 violações."
keep_tokens: "medir_projectile_impact_late_runtime, comparar_projectile_impact_late, 144 seeds, q20, q25, q30, paridade 6/6"
---

# Sessão 2026-11-12-04: Lote 2 Impactos Runtime C99 e Comparador

## 1. Contexto e Roteamento
- **Workstream:** `paridade-impactos-3d`.
- **Rota:** `runtime-comparador` (Triunvirato).
- **Maker:** GPT-6.1 Sol via `tools/dispatch.ps1` (`effort="high"`).
- **Juiz de Portão & Orquestrador:** Antigravity.

## 2. Componentes Entregues
1. `tools/godot_ref/medir_projectile_impact_late_runtime.c`:
   - Executável C99 determinístico medindo `vfx_Projectile01_Impact` e `vfx_Projectile02_Impact` nos quadros 20, 25 e 30.
   - Buffer estático de pixels (`pixels[WIDTH * HEIGHT]`), zero alocações dinâmicas por quadro simulado.
   - Funções $\le 30$ linhas, arquivo com 150 linhas (teto $\le 500$L), $\le 4$ parâmetros.
2. `tools/godot_ref/comparar_projectile_impact_late.py`:
   - Validador estrito de metadados, 144 seeds, tolerância inclusiva em $[0.85, 1.15]$, $SE \le 5\%$.
3. `tests/test_comparar_projectile_impact_late.py`:
   - 24 testes unitários cobrindo amostras incompletas, duplicatas, tipos de semente, limites de razão e formato de CSV.
4. `CMakeLists.txt`:
   - Registrado executável `medir_projectile_impact_late_runtime` e teste `comparar_projectile_impact_late`.

## 3. Auditoria do Juiz e Prova de Mutantes
- **Mutante 1** (`0.85 -> 0.86` no comparador): falhou isoladamente em `test_ratio_boundaries_are_inclusive(value=85)`. Morto e restaurado.
- **Mutante 2** (`144 -> 143 seeds`): falhou isoladamente pela ausência de `14400007`. Morto e restaurado.

## 4. Medição Real do Runtime C99 em 144 Seeds
Execução completa de `medir_projectile_impact_late_runtime 1 144` contra `projectile_impact_late.json`:
- `vfx_Projectile01_Impact`:
  - q20: nossa 172.49 vs Godot 171.76 ($SE = 0.789\%$) $\to$ **razão 1.004 (PASS)**
  - q25: nossa 199.99 vs Godot 201.43 ($SE = 0.807\%$) $\to$ **razão 0.993 (PASS)**
  - q30: nossa 237.13 vs Godot 239.84 ($SE = 0.797\%$) $\to$ **razão 0.989 (PASS)**
- `vfx_Projectile02_Impact`:
  - q20: nossa 28.75 vs Godot 28.72 ($SE = 1.737\%$) $\to$ **razão 1.001 (PASS)**
  - q25: nossa 15.72 vs Godot 16.31 ($SE = 2.020\%$) $\to$ **razão 0.964 (PASS)**
  - q30: nossa 7.97 vs Godot 8.10 ($SE = 2.890\%$) $\to$ **razão 0.983 (PASS)**

**Resultado:** Paridade 6/6 de primeira tentativa, todas as 6 medições dentro de $[-3.6\%, +0.4\%]$ da referência oficial do Godot 4.7.2.

## 5. Portões Finais
- Desktop: **87/87 PASS (100%)**
- Web: **1/1 PASS** (`wasm_paridade`)
- `python tools/check_rules.py`: **0 violações, 0 exceções**
- `python tests/test_git_check.py`: **OK**
