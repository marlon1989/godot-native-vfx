# Spec de Medição: Oráculo 24 Seeds — `AoE01` Composto (`ALL`)

## 1. Contexto e Rota
- **Workstream:** `medicao-aoe01-v020`
- **Rota:** `oraculo` (somente aferição e diagnóstico contra referência real Godot `4.7.2-stable`; nenhuma edição em `src/`, `web/` ou `tests/fixtures/`).
- **Base medida:** HEAD `895e7d2` (`master`, pós-Lote 4 e specs registradas).
- **Motivação:** após Lote 1 (`a2a781b`, `AoE01/ShockwaveRings`) e Lote 4 (`a232bc5`), `AoE01 ALL` em triagem curta de 3 seeds (`100007, 1200007, 2400007`) bateu bem fora do pico (`q15, q25, q45, q70, q90` em `0.91..1.01`), mas mostrou desvio concentrado na janela da explosão (`q30..q38`: `q30 b15 r=0.479`, `q35 b15 r=0.779`, `q35 rgb20 d=(10.3, 13.2, 14.6)` e `q55 b15 r=1.154`). Falta separar estatisticamente com `24` seeds o que é variação aleatória de `ImpactParticles` (`rand=1`) do que é desvio real em `ImpactFlare`/`HalfSphere`/`glow`.

## 2. Parâmetros Pré-Fixados (Antes da Coleta — Não Alterar Após Medir)
- **Cena e Câmera Godot `4.7.2-stable`:** `tools/godot_ref/RunRef.gd` / `RunRef.tscn` + `tools/godot_ref/override.cfg`, `640×360`, `--fixed-fps 60`, `--quit-after 96` (quadros `q0..q95`), fundo sólido `(24, 24, 32)`, removendo apenas `Scene/Mountains` e `Scene/Ground`, sem fog/DOF, preservando `WorldEnvironment` (glow) e `Camera3D` de `Scenes/VFX_AoE.tscn`, `AoE01` na origem com `use_fixed_seed = true` em todos os nós `GPUParticles3D`.
- **Runtime:** `dump_prefab.exe` linkado contra `build/desktop/libvfxcore.a` do HEAD `895e7d2` (equivalente para `particles3d`), JSON importado via `tests/godot_import_util.js` de `Prefabs/AoE01.tscn` + `camera` e `glow` de `Scenes/VFX_AoE.tscn`, fundo `(24, 24, 32)`, `q0..q95`.
- **Amostra de Seeds:** `24` seeds canônicas `s_k = 100000 * k + 7` (`k = 1..24`: `100007 .. 2400007`), reaproveitando as `3` já gravadas no mesmo formato (`100007, 1200007, 2400007` => `21` novas capturas Godot + `24` execuções de `dump_prefab.exe`).
- **Quadros avaliados:** `q15`, `q25`, `q30`, `q35`, `q45`, `q55`, `q70`, `q90` (`8` quadros em `ALL` `640×360`).
- **Métricas (aritmética exata `Fraction`, luma `L = 299*R + 587*G + 114*B` em milésimos, `L_fundo = 22906`):**
  1. `b15` (`L >= L_fundo + 15000`), `b60` (`L >= L_fundo + 60000`), `flux_b` (`sum(max(L - L_fundo, 0)) / 1000`), `d5` (`L <= L_fundo - 5000`), `flux_d` (`sum(max(L_fundo - L, 0)) / 1000`).
     - Critério: `|Ā_nossa / Ā_godot - 1| <= 0.15`, com `SE = stdev(godot) / sqrt(24) / Ā_godot <= 5%` (`Ā_godot > 0`). Caso contrário: `"não mensurável com 24 seeds"`.
  2. `rgb20` (`L >= L_fundo + 20000`, média das 24 seeds; vazia em alguma seed => `"não mensurável"`).
     - Critério: `|R_nossa - R_godot| <= 6`, `|G_nossa - G_godot| <= 6`, `|B_nossa - B_godot| <= 6`.

## 3. Entregáveis e Protocolo de Saída
1. Coletar as `24` seeds no Godot e runtime e limpar todos os arquivos temporários copiados para `sprites/demo/` (`git status --short` contendo apenas esta spec).
2. Computar a tabela completa dos `8` quadros (`48` métricas avaliadas).
3. Se houver `FALHA` mensurável (especialmente em `q30` ou `q35`), isolar por camada na `seed 100007` (`ImpactFlare`, `ImpactParticles`, `HalfSphere`, `ShockwaveGround`, `ShockwaveRings`, `GroundMarkBright`) mantendo índices originais das camadas (via `RunRef.gd` e desabilitação sem deslocar seeds em `layers[]`) antes de propor eventual Lote 5.
