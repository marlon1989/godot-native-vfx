# Spec de Medição: Oráculo 24 Seeds — Projéteis Compostos (`vfx_Projectile01` e `vfx_Projectile02`)

## 1. Contexto e Rota
- **Workstream:** `medicao-projeteis-compostos-v020`
- **Rota:** `oraculo` (somente aferição e diagnóstico contra referência real Godot `4.7.2-stable`; nenhuma edição em `src/`, `web/` ou `tests/fixtures/`).
- **Base medida:** HEAD `fa151a0` (inclui Lote 2 `c5fbe1c` em `BeamInside` e Lote 3 `68d6cfe` em `trail3d` HDR).
- **Motivação:** a triagem curta em `3` seeds mostrou `q45` com `SE = 6.55%` e `rgb20 d = (17.11, 14.49, 5.07)` (`vfx_Projectile01`) / `(10.45, 13.22, 13.48)` (`vfx_Projectile02`), o que pode misturar ruído amostral pequeno com eventual desvio remanescente de `FloatingParticles`, `Smoke`, `Muzzle` ou `Capsule`.

## 2. Parâmetros Pré-Fixados (Antes da Coleta — Não Alterar Após Medir)
- **Cena e Câmera Godot `4.7.2-stable`:** `RunProjFly.gd` / `RunProjFly.tscn` + `tools/godot_ref/override.cfg`, `640×360`, `--fixed-fps 60`, `--quit-after 48` (quadros `q0..q47`), fundo sólido `(24, 24, 32)`, sem cenário/fog/DOF, mantendo `WorldEnvironment` (glow) e `Camera3D` de `Scenes/VFX_Projectile.tscn`. Projétil na origem `(0, 0, 0)` com `direction = Vector3.FORWARD` (`[0, 0, -14]`), `use_fixed_seed = true` em todos os nós `GPUParticles3D` (inclusive filhos instanciados como `Muzzle`).
- **Runtime:** `dump_prefab.exe` linkado contra `build/desktop/libvfxcore.a` do HEAD `fa151a0`, com JSON importado via `tests/godot_import_util.js` (`Prefabs/vfx_Projectile01.tscn`, `Prefabs/vfx_Projectile02.tscn`) + `camera` e `glow` de `tests/fixtures/6g/import_Scenes_VFX_Projectile.json`, fundo `(24, 24, 32)`, `q0..q45`.
- **Amostra de Seeds:** `24` seeds canônicas `s_k = 100000 * k + 7` (`k = 1..24`: `100007 .. 2400007`), já com reuso eventual das 3 seeds de controle se geradas no mesmo HEAD.
- **Quadros avaliados:** `q3`, `q8`, `q15`, `q25`, `q35`, `q45` (`6` quadros × `2` prefabs = `12` células).
- **Métricas (aritmética exata `Fraction`, luma `L = 299*R + 587*G + 114*B` em milésimos, `L_fundo = 22906`):**
  1. **Luminância e Área Brilhante:** `b15` (`L >= L_fundo + 15000`), `b60` (`L >= L_fundo + 60000`) e `flux_b` (`sum(max(L - L_fundo, 0)) / 1000`).
     - Critério: `|Ā_nossa / Ā_godot - 1| <= 0.15`.
     - Pré-condição: erro-padrão relativo do Godot `SE = stdev(godot) / sqrt(24) / Ā_godot <= 5%` (`Ā_godot > 0`). Se `SE > 5%` ou `Ā_godot == 0`, registrar como `"não mensurável com 24 seeds"` (sem afrouxar faixa nem SE).
  2. **Oclusão Escura (`Smoke` + `*Dark`):** `d5` (`L <= L_fundo - 5000`) e `flux_d` (`sum(max(L_fundo - L, 0)) / 1000`).
     - Mesma regra `[0.85, 1.15]` e `SE <= 5%` nos quadros em que `Ā_godot > 0` (`q15..q45`).
  3. **Cor Média (`rgb20`):** média dos canais `[R, G, B]` dos pixels com `L >= L_fundo + 20000` (cada lado com sua máscara, média das 24 seeds; vazia em alguma seed => `"não mensurável"`).
     - Critério: `|R_nossa - R_godot| <= 6`, `|G_nossa - G_godot| <= 6`, `|B_nossa - B_godot| <= 6`.

## 3. Entregáveis e Protocolo de Saída
1. Executar `48` capturas Godot (`2` prefabs × `24` seeds; aproveitando as `6` já gravadas no mesmo formato = `42` novas, ~6–7 min) + `48` execuções de `dump_prefab.exe`. Limpar sempre arquivos temporários copiados para `sprites/demo/` (`git status --short` vazio além desta spec).
2. Computar a tabela completa (`b15`, `b60`, `flux_b`, `d5`, `flux_d`, `rgb20`, `SE%`, veredito por quadro).
3. Se todos os quadros mensuráveis passarem (`0` falhas), emitir veredito de conformidade e listar quaisquer itens `"não mensurável com 24 seeds"` (indicando se valeria escalar para 48/96 seeds apenas nesses itens).
4. Se alguma célula mensurável falhar (`FALHA` fora de `[0.85, 1.15]` ou `rgb20 > 6` com `SE <= 5%`), gerar crops `2×` comparativos no quadro falho e isolar por camada (`Smoke`, `FloatingParticles*`, `Muzzle/*`, `Capsule*`) em `1` seed de triagem antes de propor spec de eventual Lote 4.
