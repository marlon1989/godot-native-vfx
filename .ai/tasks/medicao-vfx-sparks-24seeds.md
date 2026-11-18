# Spec de Medição: Oráculo 24 Seeds — `VFX_Sparks` (`VFX_Sparks01` + `VFX_Sparks02`)

## 1. Contexto e Rota
- **Workstream:** `medicao-vfx-sparks-v020`
- **Rota:** `oraculo` (somente aferição e diagnóstico contra referência real Godot `4.7.2-stable`; nenhuma edição em `src/`, `web/` ou `tests/fixtures/`).
- **Base medida:** HEAD `940b5f3` (`master`, pós-Lote 4 e `/compact`).
- **Motivação:** a suíte atual (`ctest -R sparks`: `sparks_streaks`, `comparar_sparks`, `paridade_sparks`) passa `3/3`, mas mede apenas `thr=60` em `q36, q38, q40` (`VFX_Sparks01`) e `q16, q32, q38` (`VFX_Sparks02`). A triagem `q0..q45` em 3 seeds (`100007, 1200007, 2400007`) revelou anomalias sistemáticas em `VFX_Sparks01` (`explosiveness = 0.0`): arranque vazio em `q0` (`b60 R=2,0,1 vs G=58,24,36`), `q3 b60 r=0.17`, e excesso de `b60` em `q15` (`r=2.15`) e `q30..q31` (`r=3.46..3.79`).

## 2. Parâmetros Pré-Fixados (Antes da Coleta — Não Alterar Após Medir)
- **Cena e Câmera Godot `4.7.2-stable`:** `RunSparksAll.gd` / `RunSparksAll.tscn` + `tools/godot_ref/override.cfg`, `640×360`, `--fixed-fps 60`, `--quit-after 48` (quadros `q0..q47`), fundo sólido `(24, 24, 32)`, removendo apenas geometria visível do cenário (`Scene/Mountains`, `Scene/Cube`, `Scene/Ground/MeshInstance3D`) e desligando fog/DOF, preservando `WorldEnvironment` (glow), `Camera3D` e colisão invisível do chão (`topo = -0.9`), com `use_fixed_seed = true` em `VFX_Sparks01/Sparks` e `VFX_Sparks02/Sparks`.
- **Runtime:** `dump_prefab.exe` linkado contra `build/desktop/libvfxcore.a` do HEAD `940b5f3`, JSON importado via `tests/godot_import_util.js` de `Scenes/VFX_Sparks.tscn` (`color_space: "linear"`, `floor: -0.9`, `camera` e `glow`), fundo `(24, 24, 32)`, `q0..q45`.
- **Amostra de Seeds:** `24` seeds canônicas `s_k = 100000 * k + 7` (`k = 1..24`: `100007 .. 2400007`), reaproveitando as 3 já capturadas no mesmo formato (`100007, 1200007, 2400007` => `21` novas capturas Godot + `24` execuções de `dump_prefab.exe`).
- **Recortes espaciais:** `ALL` (`640×360` completo), `VFX_Sparks02` (`y < 195`, `explosiveness = 1.0`) e `VFX_Sparks01` (`y >= 195`, `explosiveness = 0.0`).
- **Quadros avaliados:** `q0`, `q3`, `q15`, `q30`, `q36`, `q40` (`6` quadros × `3` recortes = `18` células).
- **Métricas (aritmética exata `Fraction`, luma `L = 299*R + 587*G + 114*B` em milésimos, `L_fundo = 22906`):**
  1. `b15` (`L >= L_fundo + 15000`), `b60` (`L >= L_fundo + 60000`) e `flux_b` (`sum(max(L - L_fundo, 0)) / 1000`).
     - Critério: `|Ā_nossa / Ā_godot - 1| <= 0.15`, com `SE = stdev(godot) / sqrt(24) / Ā_godot <= 5%` (`Ā_godot > 0`). Caso contrário: `"não mensurável com 24 seeds"`.
  2. `rgb20` (`L >= L_fundo + 20000`, média das 24 seeds; vazia em alguma seed => `"não mensurável"`).
     - Critério: `|R_nossa - R_godot| <= 6`, `|G_nossa - G_godot| <= 6`, `|B_nossa - B_godot| <= 6`.

## 3. Entregáveis e Protocolo de Saída
1. Capturar todas as `24` seeds no Godot e no runtime (`dump_prefab.exe`), removendo os arquivos temporários de `sprites/demo/` ao final (`git status --short` contendo apenas esta spec).
2. Computar a tabela completa (`ALL`, `VFX_Sparks02`, `VFX_Sparks01` × `q0, q3, q15, q30, q36, q40`) com `b15`, `b60`, `flux_b`, `rgb20`, `SE%` e veredito.
3. Se houver `FALHA` mensurável (`q0, q3, q15, q30`), gerar crops `2×` comparativos e isolar em `1` seed (`100007`) a causa em `VFX_Sparks01` (arranque `q0` e virada de ciclo `q30` em `explosiveness = 0.0` vs Godot `4.7.2-stable`) antes de propor eventual Lote 5.
