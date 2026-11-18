# Lote 4: Ordenação Unificada por `priority` entre `particles3d` e `trail3d` em `vfx_3d.c`

## 1. Contexto e Objetivo
- **Workstream:** `paridade-trail3d-priority-v020`
- **Rota:** `critico` — Maker `GPT-6.2 Astra (xhigh)` (`systems_critical_coder`); Checker `GPT-6.2 Astra (xhigh)` (`gate_judge_auditor`, `-s read-only`, `-MakerEng 65`) via `tools/dispatch.ps1`.
- **Oráculo de Referência:** Godot `4.7.2-stable` sem cenário (`RunProjFly.gd`, `640×360`, 60 fps, fundo `(24, 24, 32)`), medição de 24 seeds (`100007..2400007`) em `.ai/tasks/medicao-projeteis-compostos-24seeds.md`.
- **Problema Isolado (HEAD `fa151a0`):**
  - Em `vfx_Projectile01.tscn` e `vfx_Projectile02.tscn`, `TrailBright` e `TrailDark` possuem `render_priority = 0` (`ShaderMaterial` com `blend_mix`), atrás de `CapsuleDark` (`1`), `BeamInside` (`1`), `CapsuleBright` (`2`) e `CapsuleSmall` (`3`).
  - Hoje `web/godot_import.js` (`camadaTrilha`) não importa `priority`, `VfxTrail3d` (`src/vfx.h`) não armazena `priority`, e `src/vfx_3d.c` (`order_of` + `vfx_3d_draw`) ordena apenas `VFX_LAYER_PARTICLES3D`, chamando `draw_trails` sempre **depois** de todas as partículas (`src/vfx_3d.c:401`). Com `BLEND_ALPHA`, `TrailDark` e `TrailBright` sobrescrevem a cabeça luminosa (`CapsuleBright` / `CapsuleSmall`) e erodem a energia HDR antes do `vfx_glow_apply`.
  - **Evidência causal (24 seeds e ablação `seed 100007`):**
    - Composto atual (`ALL`, 24 seeds): `vfx_Projectile01 q45 b15 = 0.831` (`rgb20 d = (15.91, 13.55, 5.06)`); `vfx_Projectile02 q25 b15 = 0.849`, `q45 b15 = 0.822` (`rgb20 d = (7.63, 9.04, 9.02)`).
    - Só remover `TrailDark` na `seed 100007` já recupera `vfx_Projectile02 q25 b15` de `0.841` para `1.064`, `q45 b15` de `0.723` para `0.873`, e `q45 rgb20` de `d=(11.8, 15.9, 15.8)` para `(5.4, 4.4, 3.1)`. Em `vfx_Projectile01 q45`, `b15` sobe de `0.768` para `0.849`, faltando a inversão de `TrailBright` para `priority = 0` antes de `CapsuleBright/Small`.

## 2. Requisitos Técnicos e Contrato
1. **Importador JS (`web/godot_import.js`):**
   - Em `camadaTrilha(no, r, inicio)`, extrair `priority` de `material_override` (se presente) ou `draw_pass_1.material`, com padrão `0`, usando o mesmo `opt(m?.props?.render_priority, 0)` de `material()`.
   - Emitir `priority` no objeto JSON de `trail3d` (`tests/fixtures/6g` e `6h` não contêm `trail3d`; `regen_fixtures.js` deve manter `0` diferenças).
2. **Struct e Parser C99 (`src/vfx.h`, `src/vfx_json3d.c`):**
   - Adicionar `int priority;` em `VfxTrail3d` (`src/vfx.h`), mantendo `sizeof(VfxEffect)` inalterado.
   - Em `parse_trail3d` (`src/vfx_json3d.c`), aceitar campo opcional `"priority"` inteiro em `[-128, 127]` via `int_in(&k, "priority", (Faixa){-128, 127, 1}, &t->priority)` (padrão `0` quando ausente, retrocompatível com fixtures existentes como `tests/fixtures/recarga/trail3d.json`), preservando `src/vfx_json3d.c <= 500` linhas.
3. **Fila Única de Desenho 3D (`src/vfx_3d.c`):**
   - Incluir `VFX_LAYER_TRAIL3D` em `key_of` e `order_of` (removendo `has_trail` / `draw_trails` pós-partículas), ordenando `particles3d` e `trail3d` juntos pela mesma chave `(priority, dist2, layer)`:
     - `prio`: `l->as.trail3d.priority` (para `trail3d`) ou `l->as.particles3d.priority` (`particles3d`).
     - `origin`: `vfx_p3d_origin(tf, vfx_layer_velocity(e, l), frame, o)` usando `l->as.trail3d.transform` ou `l->as.particles3d.transform`.
   - No loop único de `vfx_3d_draw`, despachar `vfx_trail3d_draw(&l->as.trail3d, &trails[i], ctx.cam, frame - l->start)` quando `l->type == VFX_LAYER_TRAIL3D`, respeitando `vfx_layer_live` e estado `rlgl` (`rlDisableDepthMask()`).
4. **Testes, Prova de Mutante e Re-Aferição no Oráculo:**
   - **JS (`tests/test_godot_import.js`, `tests/test_godot_arquivos.js`):** validar `render_priority` via `material_override` e `draw_pass_1.material` em `trail3d` (default `0`, positivo e negativo) e `TrailBright`/`TrailDark` em `vfx_Projectile01.tscn` e `vfx_Projectile02.tscn`.
   - **C parser (`tests/test_vfx_json3d.c`):** validar `"priority"` opcional em `trail3d` (default `0`, valor válido `-2`/`2`) e rejeição de fora da faixa (`300`).
   - **GPU (`tests/test_draw3d.c`):** validar que `trail3d` (`priority: 0`, preto/alfa) desenhado após no JSON ou antes de `particles3d` (`priority: 1`, aditivo/branco) fica **atrás** da partícula `priority: 1`, e vice-versa (`trail3d` com `priority: 2` cobre `particles3d` `priority: 0`) — matando um mutante que ignore `priority` de `trail3d` ou desenhe `trail3d` sempre por último.
   - **Oráculo 24 seeds (`vfx_Projectile01`, `vfx_Projectile02`):** reimportar JSONs e re-rodar `comparar_proj_compostos.py` nas mesmas 24 seeds capturadas do Godot (`comp_godot/`), comparando `q25`/`q45` `b15` e `rgb20` contra a linha de base atual (`fa151a0`), e registrar separadamente os efeitos esperados do `Muzzle` (`q3 b60`, `q35 d5`).

## 3. Padrões de Código e Portão
- **Limites (`tools/check_rules.py`):** funções <= 30 linhas, arquivos <= 500 linhas, parâmetros <= 4.
- **Portão Verde obrigatório (`exit 0`):**
  - `cmake --workflow --preset desktop && cmake --workflow --preset web`
  - `python tools/check_rules.py`
  - `python tests/test_git_check.py`
  - Revisão estática 1 turno (`-s read-only`) pelo `@checker` `GPT-6.2 Astra (xhigh)`.
