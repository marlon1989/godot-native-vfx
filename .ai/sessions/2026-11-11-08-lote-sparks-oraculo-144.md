---
abstract: "Oráculo oficial e comparador de VFX_Sparks em 144 seeds contra o Godot 4.7.2 real."
summary: "96 seeds Godot resultaram em SE 5,84% em Sparks01; expandido empiricamente para 144 seeds, todas as 6 medições alcançaram SE <= 5% sem máscaras vazias. Fixture sparks.json gerada. Maker Claude Fable 5.2 implementou medir_sparks_runtime.c, comparar_sparks.py e test_comparar_sparks.py (15 testes). Checker GPT-5.6 Sol apontou 3 bloqueadores (tipagem estrita de metadados, separação do teste de seed duplicada e faixa unsigned em C), corrigidos e ampliados para 20 testes. CTest 85/85 desktop e 1/1 web, check_rules 0."
keep_tokens: "VFX_Sparks, sparks.json, 144 seeds, medir_sparks_runtime, comparar_sparks, Fable 5.2, Sol high, SE <= 5%"
---

# Sessão 2026-11-11-08: Lote Sparks Oráculo 144 Seeds

## 1. Contrato e Roteamento
- **Rota:** `oraculo` (Triunvirato).
- **Maker:** Claude Fable 5.2 (`effort="high"`).
- **Checker:** GPT-5.6 Sol (`effort="high"`).
- **Orquestrador:** Antigravity.

## 2. Investigação Empírica da Variância
- Na medição inicial com 96 seeds:
  - `VFX_Sparks02` (burst) convergiu com $SE \le 3,5\%$.
  - `VFX_Sparks01` (contínuo com ricochete no chão) apresentou $\sigma/\mu \approx 0,58$, resultando em $SE \approx 5,84\%$, violando o teto inegociável de 5%.
- Com a expansão para 144 seeds ($s_k = 100000k + 7, k=1..144$) renderizadas em paralelo com o executável real do Godot 4.7.2:
  - `VFX_Sparks01`: q36 $SE=4,72\%$, q38 $SE=4,83\%$, q40 $SE=4,94\%$ (todas $\le 5\%$, 0 vazias).
  - `VFX_Sparks02`: q16 $SE=2,37\%$, q32 $SE=1,94\%$, q38 $SE=2,85\%$ (todas $\le 5\%$, 0 vazias).
- Fixture oficial `tests/fixtures/godot_ref/sparks.json` gravada com `VFX_UPDATE_BASELINE=1`.

## 3. Entrega do Maker (Claude Fable 5.2)
- `tools/godot_ref/medir_sparks_runtime.c`: executável determinístico em C99.
- `tools/godot_ref/comparar_sparks.py`: comparador estatístico com validação de razão em $[0,85, 1,15]$.
- `tests/test_comparar_sparks.py`: 15 testes iniciais.
- `CMakeLists.txt`: novos alvos `medir_sparks_runtime` e teste `comparar_sparks`.
- Morte de 5 mutantes no comparador comprovada.

## 4. Auditoria do Checker (GPT-5.6 Sol) e Correções
- Parecer inicial: **BLOCK** em 3 pontos:
  1. *Tipagem de metadados frouxa*: `True == 1` e `100007.0 == 100007` eram aceitos. Corrigido com validação estrita de tipo `type(actual) is type(value)` e recursiva em listas.
  2. *Teste de seed duplicada com causa mascarada*: corrigido separando `test_missing_seed_fails` e `test_duplicate_seed_fails` com 289 linhas para isolar a guarda `key in data`.
  3. *Faixa de sementes em C*: `last > 42949` com `int` estourava signed 32-bit em $k=21475$. Corrigido para `last > 144` e cálculo com `unsigned int`.
- Suite ampliada para 20 testes unitários verdes.

## 5. Medição do Runtime contra o Oráculo
`build/desktop/medir_sparks_runtime.exe 1 144` revelou o estado real do runtime:
- `VFX_Sparks01`: razões 0,569 a 0,658 (déficit de 34% a 43%).
- `VFX_Sparks02`: razões 0,172 a 0,829 (déficit de 83% no quadro 38 do 2º burst).
- O harness demonstrou sensibilidade e ausência de falsos positivos, pronto para guiar o próximo lote de calibragem da dinâmica de partículas.

## 6. Portões Verificados
- `cmake --workflow --preset desktop`: **85/85 PASS** (100%).
- `cmake --workflow --preset web`: **1/1 PASS** (`wasm_paridade`).
- `python tools/check_rules.py`: **0 violações, 0 exceções**.
- `python tests/test_git_check.py`: **OK**.
