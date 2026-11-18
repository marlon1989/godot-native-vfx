# Lote 1: Paridade de `randomness` em `particles3d` (`AoE01 ShockwaveRings`)

## 1. Contexto e Objetivo
- **Workstream:** `paridade-shockwave-randomness-v020`
- **Rota:** `gpu-cor` / `critico` — Maker `GPT-6.2 Astra (xhigh)` (`systems_critical_coder`); Checker `GPT-6.2 Astra (xhigh)` (`gate_judge_auditor`, `-s read-only`, `-MakerEng 65`) via `tools/dispatch.ps1`.
- **Oráculo de Referência:** Godot `4.7.2-stable` sem cenário (`tools/godot_ref/RunRef.gd -- AoE01 ShockwaveRings <seed>`), `640×360`, 60 fps, fundo `(24, 24, 32)`, `24` seeds canônicas `s_k = 100000*k + 7` (`k = 1..24`).
- **Falha Red Medida (HEAD `5ca7cec`, `SE <= 1.79%`):**
  - `q45`: área (`thr=15`) razão `1.069` (`SE=1.19%`), fluxo razão `1.059`.
  - `q55`: área (`thr=15`) razão `1.086` (`SE=1.38%`), fluxo razão `1.109`.
  - `q70` (**FALHA**): área (`thr=15`) nossa `2313.29` vs Godot `2961.21` (`SE=1.79%`, **razão `0.781`**); área (`thr=30`) nossa `297.75` vs Godot `1753.71` (`SE=1.78%`, **razão `0.170`**); fluxo nossa `75.3M` vs Godot `119.4M` (`SE=1.58%`, **razão `0.631`**).
- **Causa Raiz Isolada:**
  - `src/vfx_particles3d.c` lê e ignora `c->randomness` (`0.7` em `ShockwaveRings`, `amount = 5`, `explosiveness = 0.5`, `life = 30`).
  - No Godot `4.7.2`, zerar `randomness = 0.0` derruba `q70` de `112.0M` para `68.2M` (alinhando com os `63.2M` do runtime atual) e desloca o último quadro vivo de `q75` para `q74`.

## 2. Requisitos Técnicos e Contrato
1. **Aferição do Modelo do Godot `4.7.2`:**
   - Determinar e documentar a fórmula de deslocamento/fase de emissão para `randomness > 0` com `explosiveness < 1` (preservando comportamento idêntico quando `randomness == 0` ou `explosiveness == 1`).
2. **Implementação C99 (`src/vfx_particles3d.c`):**
   - Aplicar `c->randomness` na emissão determinística por seed da camada (`VfxSim3d`), mantendo `vfx_p3d_reset` e reuso de estado em `tests/test_reload.c` determinísticos byte a byte.
   - Zero regressão nas suítes existentes (`godot_faiscas`, `godot_ref`, `paridade_sparks`, `paridade_projectile`, `paridade_projectile_impact_late`, `comparar_aoe` e `AoE02/ShockwaveRings`).
3. **Testes e Prova de Mutante (`tests/test_particles3d.c` + aferição 24 seeds):**
   - Adicionar teste unitário em `tests/test_particles3d.c` validando o deslocamento de emissão para `randomness > 0`, com morte comprovada de mutante isolado (ao desligar `randomness`).
   - Validar `AoE01 ShockwaveRings` nas `24` seeds nos quadros `45`, `55` e `70` contra o Godot `4.7.2` com critério fixado de razão em `[0.85, 1.15]` (áreas `thr=15` e `thr=30` e fluxo acima do fundo).

## 3. Padrões de Código e Portão
- **Limites (`tools/check_rules.py`):** funções $\le 30$ linhas, arquivos $\le 500$ linhas, parâmetros $\le 4$.
- **Portão Verde obrigatório (`exit 0`):**
  - `cmake --workflow --preset desktop && cmake --workflow --preset web`
  - `python tools/check_rules.py`
  - `python tests/test_git_check.py`
  - Revisão estática 1 turno (`-s read-only`) pelo `@checker` `GPT-6.2 Astra (xhigh)`.
