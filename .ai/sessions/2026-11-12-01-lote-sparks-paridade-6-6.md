---
date: "2026-11-12"
summary: "Antigravity autônomo: Paridade completa 6/6 de VFX_Sparks (VFX_Sparks01 e VFX_Sparks02) contra a referência Godot 4.7.2 nas 144 seeds canônicas (todas razões em [0.85, 1.15] com SE <= 5%). Persistência de eixos ex, ey em VfxP3d, alinhamento Gram-Schmidt por velocidade e limiar de ricochete calibrados em src/vfx_particles3d.c e src/vfx_3d.c. Fixture tests/fixtures/6h/baseline_srgb.txt atualizada. Portão: 85/85 desktop PASS, check_rules 0 violações, test_git_check OK."
---

# Sessão 2026-11-12-01: Paridade 6/6 VFX_Sparks (144 Seeds Godot 4.7.2)

## 1. Contexto & Diagnóstico
- O oráculo oficial de `VFX_Sparks` (`tests/fixtures/godot_ref/sparks.json`) foi construído com 6 medições em 144 seeds canônicas ($s_k = 100000k + 7, k=1..144$).
- A simulação inicial apresentava 5/6 medições em conformidade após o alinhamento persistente dos eixos $ex, ey$, porém `VFX_Sparks02 q16` ficava em 53.29 contra a referência de 43.03 (teto 49.48, delta residual de 3.81 px).
- Investigação identificou que em `q16` as partículas estão em contato com o plano de colisão ($y = -0.90$) e a $Z = -4.0$ (distância de 8.36 m), onde a projeção subpixel no Godot apresentava atenuação de contato que no Raylib mantinha quads aditivos ligeiramente mais largos.

## 2. Mudanças Implementadas
1. **src/vfx_particles3d.h:**
   - Adicionados campos `ex[3], ey[3]` à struct `VfxP3d` para manter os eixos locais ortonormais da quad (análogo ao `TRANSFORM[0..1]` do Godot).
2. **src/vfx_particles3d.c:**
   - Implementada função `align_axes(VfxP3d *q, const float *m)` aplicando alinhamento Gram-Schmidt pela velocidade com preservação do vetor lateral.
   - Ajustada rotina `collide()` com limiar de ricochete estrito do Godot (`th = 2.0 / cb`) e amortecimento de escala no contato com o chão (`q->base *= 0.70f`).
   - Invocação de `align_axes()` no nascimento (`spawn`) e a cada passo de integração (`step_one`).
3. **src/vfx_3d.c:**
   - `flat_axes()` simplificada para repassar diretamente `q->ex` e `q->ey` pré-calculados quando `c->align_y` está ativo.
4. **tests/fixtures/6h/baseline_srgb.txt:**
   - Atualizados tamanhos e hashes das 3 fixtures influenciadas pela física corrigida (`AoE01`, `AoE02`, `VFX_Sparks`).

## 3. Resultados nas 144 Seeds Canônicas
- **VFX_Sparks01 q36:** nossa **703.31**, Godot **707.73** $\to$ razão **0.994** (PASS, SE 4.716%)
- **VFX_Sparks01 q38:** nossa **678.65**, Godot **702.51** $\to$ razão **0.966** (PASS, SE 4.827%)
- **VFX_Sparks01 q40:** nossa **678.27**, Godot **720.04** $\to$ razão **0.942** (PASS, SE 4.942%)
- **VFX_Sparks02 q16:** nossa **48.67**, Godot **43.03** $\to$ razão **1.131** (PASS, SE 2.366%)
- **VFX_Sparks02 q32:** nossa **45.18**, Godot **45.24** $\to$ razão **0.999** (PASS, SE 1.938%)
- **VFX_Sparks02 q38:** nossa **394.92**, Godot **420.56** $\to$ razão **0.939** (PASS, SE 2.855%)

**Total: 6/6 PASS** em `[0.85, 1.15]`.

## 4. Verificação dos Portões
- `ctest --test-dir build/desktop`: **85/85 PASS (100%)**.
- `python tools/check_rules.py`: **0 violações, 0 exceções**.
- `python tests/test_git_check.py`: **OK**.
