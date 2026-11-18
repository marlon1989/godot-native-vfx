# Lote 2: Paridade de `GPUParticles3D` sem `process_material` (`BeamInside`)

## 1. Contexto e Objetivo
- **Workstream:** `paridade-projectile-beaminside-v020`
- **Rota:** `infra` / `implementacao` — Maker `GPT-6.2 Sol (high)`; Checker `GPT-6.2 Astra (xhigh)` (`-s read-only`, `-MakerEng 65`) via `tools/dispatch.ps1`.
- **Oráculo de Referência:** Godot `4.7.2-stable` sem cenário (`RunProjFly.gd`, `640×360`, 60 fps, fundo `(24, 24, 32)`), prefabs `Prefabs/vfx_Projectile01.tscn` e `Prefabs/vfx_Projectile02.tscn`.
- **Falha Red Medida (HEAD `def7371`):**
  - `BeamInside` (`vfx_Projectile01.tscn` e `vfx_Projectile02.tscn`, únicos nós `GPUParticles3D` da demo sem `process_material`) importa com `gravity: [0, -9.8, 0]` em vez de `[0, 0, 0]`.
  - No Godot (`p1_BeamInside`, seed `100007`), `BeamInside` acompanha o projétil em `local_coords = true` sem cair (`cy = 206.6 -> 167.2 -> 141.9` em `q3/q25/q45`).
  - No runtime atual, a gravidade espúria `-9.8` derruba uma esfera branca para fora da cápsula (`cy = 204.6 -> 178.9 -> 178.5`, `-36.6 px` fora no `q45`), elevando `rgb20` composto para `d = (22.56, 27.03, 20.92)` (`vfx_Projectile01`) e `d = (27.42, 31.79, 26.12)` (`vfx_Projectile02`).

## 2. Requisitos Técnicos e Contrato
1. **Importador JS (`web/godot_import.js`):**
   - Em `camadaParticulas` / `movimento`, manter `gravity` padrão `[0, -9.8, 0]` quando `p.process_material` estiver presente (inclusive `ParticleProcessMaterial` vazio).
   - Quando `p.process_material` estiver ausente (`!p.process_material`), emitir `gravity: [0, 0, 0]` (nenhum shader de processo aplica aceleração gravitacional no Godot).
   - Sem alteração de `tests/fixtures/6g` nem `tests/fixtures/6h` (`regen_fixtures.js` intacto).
2. **Testes e Prova de Mutante (`tests/test_godot_import.js`, `tests/test_godot_arquivos.js`):**
   - Separar explicitamente os casos de `GPUParticles3D` sem `process_material` (`gravity = [0, 0, 0]`) e com `ParticleProcessMaterial` vazio (`gravity = [0, -9.8, 0]`).
   - Adicionar asserção em `tests/test_godot_arquivos.js` garantindo `gravity: [0, 0, 0]` em `BeamInside` de `Prefabs/vfx_Projectile01.tscn` e `Prefabs/vfx_Projectile02.tscn`.
   - Provar falha RED / mutante (com a linha corrigida revertida) e sucesso após restauração.
3. **Verificação Visual contra Godot `4.7.2-stable`:**
   - Reexportar `vfx_Projectile01.json` / `vfx_Projectile02.json` via `godot_import.js` e aferir `p1_BeamInside` (`cy` e área `b15`/`flux_b` em `q3..q45`) e `vfx_Projectile01` (`ALL` composto, eliminando a esfera branca caída em `q25..q45`).

## 3. Padrões de Código e Portão
- **Limites (`tools/check_rules.py`):** funções <= 30 linhas, arquivos <= 500 linhas, parâmetros <= 4.
- **Portão Verde obrigatório (`exit 0`):**
  - `node --test tests/test_godot_*.js tests/test_regen_fixtures.js` (e suítes Node)
  - `cmake --workflow --preset desktop && cmake --workflow --preset web`
  - `python tools/check_rules.py`
  - `python tests/test_git_check.py`
  - Revisão estática 1 turno (`-s read-only`) pelo `@checker` `GPT-6.2 Astra (xhigh)`.
