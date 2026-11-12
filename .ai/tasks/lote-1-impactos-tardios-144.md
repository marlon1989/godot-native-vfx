# Lote 1: Diagnóstico dos Nós de Partículas e Oráculo Godot Tardio (144 seeds)

## 1. Contexto e Objetivo
- **Workstream:** `paridade-impactos-3d`
- **Prefabs:** `vfx_Projectile01_Impact` (8 nós) e `vfx_Projectile02_Impact` (9 nós) em `sprites/demo/Prefabs/`
- **Nós de Partículas a Diagnosticar:**
  - `vfx_Projectile01_Impact`: `Flash`, `Shockwave`, `BeamDark`, `ImpactMarkBright`, `ImpactMarkDark`, `ImpactParticlesBright`, `ImpactParticlesDark`, `Fire`
  - `vfx_Projectile02_Impact`: `Flash`, `Shockwave`, `BeamDark`, `ImpactMarkBright`, `ImpactMarkDark`, `ImpactParticlesBright1`, `ImpactParticlesBright2`, `ImpactParticlesDark`, `ImpactBeam`
- **Problema:** O envelope tardio (quadros 20, 25 e 30 — dissipação de faíscas/fumaça e contato com o chão) não possui oráculo Godot 4.7.2 nem decomposição por nó.
- **Meta:**
  1. Decompor e diagnosticar a contribuição individual de cada nó de partícula nos quadros 20, 25 e 30.
  2. Extrair a referência oficial do Godot 4.7.2 para os dois impactos em 144 seeds canônicas ($s_k = 100000k + 7, k=1..144$) nos quadros 20, 25 e 30 com $SE \le 5\%$.
  3. Estruturar a fixture de referência canônica e comprovar a morte de mutantes.

## 2. Instruções de Implementação
1. **Ambiente e Executável Godot 4.7.2:**
   - Binário: `C:\Users\marli\OneDrive\Documentos\Godot_v4.7.2-stable_win64\Godot_v4.7.2-stable_win64_console.exe`
   - Configuração de render: 640x360, 60 fps, fundo (24, 24, 32).
   - Seguir padrão de `tools/godot_ref/override.cfg` e isolamento limpo.
2. **Runner Godot (`RunProjectile.gd` / `RunImpact.gd`):**
   - Atualizar `tools/godot_ref/RunProjectile.gd` (ou criar `RunImpact.gd`) para:
     a) Suportar `--quit-after 32` (para capturar quadros até 30).
     b) Suportar isolamento de nó individual (passando o nome do nó ou `ALL` para o prefab inteiro, idêntico à convenção estabelecida em `RunRef.gd`).
     c) Fixar a seed em todos os `GPUParticles3D` filhos (`use_fixed_seed = true`, `seed = semente`).
3. **Passo Diagnóstico (Triagem dos Nós):**
   - Executar uma triagem nas sementes de controle para cada nó individualmente nos quadros 20, 25 e 30.
   - Gerar um relatório/resumo indicando:
     - Quais nós extinguiram completamente (área 0) nos quadros tardios (ex: `Flash`, `Shockwave`).
     - Quais nós respondem pelo sinal residual nos quadros 20, 25 e 30 (ex: marcas de chão `ImpactMark`, detritos `ImpactParticles`).
4. **Extração Canônica em 144 Seeds:**
   - Para `vfx_Projectile01_Impact` e `vfx_Projectile02_Impact` (prefab completo / `ALL`):
     - Executar as 144 sementes ($s_k = 100000k + 7$ para $k = 1..144$).
     - Medir a área dos pixels com máscara $299R + 587G + 114B \ge 84912$ (luma >= fundo + 60) nos quadros 20, 25 e 30.
     - Calcular $\bar{A}$, desvio padrão $s$ e erro padrão relativo $SE = \frac{s}{\sqrt{N} \cdot \bar{A}}$.
     - **Pré-condição estatística inegociável:** $SE \le 0,05$ (5%) em todos os quadros medidos. Zero máscaras vazias.
5. **Fixture de Referência:**
   - Salvar a referência validada em `tests/fixtures/godot_ref/projectile_impact_late.json` (ou estender `projectile.json` sob guarda `VFX_UPDATE_BASELINE=1`).

## 3. Padrões de Qualidade e Portões
- **Limites:** Arquivos $\le 500$ linhas, funções $\le 30$ linhas, parâmetros $\le 4$.
- **Sem falsos positivos:** Comprovar a morte de mutantes (ex: mutante que altera o limiar de luma ou omite sementes).
- **Limpeza:** Deixar `sprites/demo` completamente limpo no git (`git status` limpo).
- **Portões:**
  - `ctest --test-dir build/desktop --output-on-failure`
  - `python tools/check_rules.py`
  - `python tests/test_git_check.py`
