---
abstract: "Oráculo Godot 4.7.2 tardio (q20, q25, q30) e diagnóstico dos 17 nós dos Impactos 3D em 144 seeds."
summary: "Triagem nos 8 nós de vfx_Projectile01_Impact e 9 nós de vfx_Projectile02_Impact isolou os nós ativos (ImpactParticlesBright e Fire no 01; ImpactParticlesBright1 e 2 no 02; 13 nós extintos em q20+). Oráculo canônico em 144 seeds (100000k+7) gerou projectile_impact_late.json com SE <= 2.89% (teto 5%) e zero máscaras vazias. Testes unitários (11 testes) e dois mutantes comprovados (luma 84913 e 143 seeds). Portão 86/86 desktop e 1/1 web, check_rules 0."
keep_tokens: "vfx_Projectile01_Impact, vfx_Projectile02_Impact, projectile_impact_late.json, 144 seeds, q20, q25, q30, SE <= 5%"
---

# Sessão 2026-11-12-03: Lote 1 Impactos Oráculo Tardio 144 Seeds

## 1. Contexto e Roteamento
- **Workstream:** `paridade-impactos-3d`.
- **Rota:** `oraculo` (Triunvirato).
- **Maker:** GPT-6.1 Sol via `tools/dispatch.ps1` (`effort="high"`).
- **Juiz de Portão & Orquestrador:** Antigravity.

## 2. Diagnóstico dos Nós nos Quadros Tardios
Triagem nas seeds canônicas de controle (100007, 7200007, 14400007) nos quadros 20, 25 e 30 revelou:
- `vfx_Projectile01_Impact`:
  - `ImpactParticlesBright`: residual q20 (66.0 px), q25 (38.67 px), q30 (14.67 px).
  - `Fire`: residual q20 (105.33 px), q25 (157.33 px), q30 (203.33 px).
  - `Flash`, `Shockwave`, `BeamDark`, `ImpactMarkBright`, `ImpactMarkDark`, `ImpactParticlesDark`: extintos (0.00 px nas 3 seeds).
- `vfx_Projectile02_Impact`:
  - `ImpactParticlesBright1`: residual q20 (26.33 px), q25 (15.00 px), q30 (5.67 px).
  - `ImpactParticlesBright2`: residual q20 (26.33 px), q25 (15.00 px), q30 (5.67 px).
  - Demais 7 nós (`Flash`, `Shockwave`, `BeamDark`, `ImpactMarkBright`, `ImpactMarkDark`, `ImpactParticlesDark`, `ImpactBeam`): extintos (0.00 px).

## 3. Extração Canônica 144 Seeds (Godot 4.7.2 Real)
Com o prefab completo (`ALL`) nas 144 seeds canônicas ($s_k = 100000k + 7, k=1..144$):
- `vfx_Projectile01_Impact`:
  - q20: $\bar{A} = 171.76$, $s = 16.26$, $SE = 0.789\%$ (0 vazias)
  - q25: $\bar{A} = 201.43$, $s = 19.51$, $SE = 0.807\%$ (0 vazias)
  - q30: $\bar{A} = 239.84$, $s = 22.94$, $SE = 0.797\%$ (0 vazias)
- `vfx_Projectile02_Impact`:
  - q20: $\bar{A} = 28.72$, $s = 5.98$, $SE = 1.737\%$ (0 vazias)
  - q25: $\bar{A} = 16.31$, $s = 3.95$, $SE = 2.020\%$ (0 vazias)
  - q30: $\bar{A} = 8.10$, $s = 2.81$, $SE = 2.890\%$ (0 vazias)
Todas as 6 medições cumpriram $SE \le 5\%$ com margem e zero máscaras vazias.

## 4. Prova dos Mutantes Mortos
- Mutante 1 (`LUMA_THRESHOLD = 84913` em vez de 84912): 6 falhas e 1 erro em `tests/test_projectile_impact_late.py`. Morto e restaurado.
- Mutante 2 (`range(1, 144)` - 143 seeds em vez de 144): 4 falhas e 1 erro em `tests/test_projectile_impact_late.py`. Morto e restaurado.

## 5. Portões Finais Verificados pelo Juiz
- `ctest --test-dir build/desktop --output-on-failure`: **86/86 PASS (100%)**
- `ctest --test-dir build/web --output-on-failure`: **1/1 PASS** (`wasm_paridade`)
- `python tools/check_rules.py`: **0 violações, 0 exceções**
- `python tests/test_git_check.py`: **OK**
