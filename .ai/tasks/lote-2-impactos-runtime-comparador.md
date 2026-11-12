# Lote 2: Runtime C99 e Comparador Estrito para Envelope Tardio dos Impactos (144 seeds)

## 1. Contexto e Objetivo
- **Workstream:** `paridade-impactos-3d`
- **Prefabs:** `vfx_Projectile01_Impact` e `vfx_Projectile02_Impact`
- **Oráculo de Referência:** `tests/fixtures/godot_ref/projectile_impact_late.json` (144 seeds, quadros 20, 25 e 30 com $SE \le 2.89\%$)
- **Meta do Lote 2:**
  1. Implementar o executável determinístico em C99 `tools/godot_ref/medir_projectile_impact_late_runtime.c` para medir os dois impactos nos quadros 20, 25 e 30 em 144 seeds ($s_k = 100000k + 7$).
  2. Implementar o comparador estatístico estrito `tools/godot_ref/comparar_projectile_impact_late.py` com critério de razão em $[0,85, 1,15]$.
  3. Implementar a suíte unitária do comparador em `tests/test_comparar_projectile_impact_late.py` com prova de mutantes mortos.
  4. Integrar ao `CMakeLists.txt` e validar todos os portões.

## 2. Requisitos Técnicos
1. **Runtime C99 (`medir_projectile_impact_late_runtime.c`):**
   - Seguir padrão de `medir_sparks_runtime.c` e `medir_projectile_runtime.c`.
   - Cenas de entrada: `tests/fixtures/6g/import_Scenes_VFX_Projectile.json` e `tests/fixtures/6g/import_Prefabs_vfx_Projectile0[12]_Impact.json`.
   - Câmera, glow e fundo (24, 24, 32) em RenderTexture 640x360.
   - Máscara de luma: $299R + 587G + 114B \ge 84912$.
   - Argumentos de linha de comando: `<k_inicio> <k_fim> [pasta_png]`. Faixa válida: $1 \le k \le 144$.
   - Formato CSV de saída: `prefab,seed,area_q20,area_q25,area_q30`.
   - Zero alocações dinâmicas por quadro simulado.
2. **Comparador Python (`comparar_projectile_impact_late.py`):**
   - Validação estrita da fixture (`validate_reference`) e do CSV de runtime (`read_runtime`).
   - Rejeição imediata de: metadados inconsistentes, seeds duplicadas ou faltantes, áreas inválidas, $SE > 5\%$.
   - Cálculo da razão $\bar{A}_{runtime} / \bar{A}_{Godot}$ para cada um dos 3 quadros (20, 25, 30) nos 2 prefabs.
   - Tolerância: $[0.85, 1.15]$. Saída exit 0 se todos passarem, exit 1 se algum falhar.
3. **Suíte de Testes Unitários (`test_comparar_projectile_impact_late.py`):**
   - Pelo menos 15 testes cobrindo: integridade de metadados, rejeição de seeds duplicadas/faltantes, amostra incompleta, SE > 5%, razão fora do intervalo [0.85, 1.15], NaN e valores malformados.
   - Comprovar morte de mutantes intencionais antes de aprovar.

## 3. Padrões de Código e Portão
- **Limites:** Arquivos $\le 500$ linhas, funções $\le 30$ linhas, parâmetros $\le 4$.
- **Portões:**
  - `ctest --test-dir build/desktop --output-on-failure`
  - `python tools/check_rules.py`
  - `python tests/test_git_check.py`
