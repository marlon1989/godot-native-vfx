---
type: Session
session_id: 2026-11-22-03-compact-exportador-godot-v2-motion-trail3d
date: 2026-11-22
route: memoria
role: memory_compactor
consolidated_by: agent
model: Gemini 4 Neon (Medium)
from_agent: compact (Gemini)
workstream_id: exportador-godot-v2-motion-trail3d
terminal_state: completed
last_commit: 32bf89f
abstract: "Exportador Godot 4.7.2 v2 Rota A (4a346a6..32bf89f): motion/end/follow (Mover + GDScript) e trail3d nativo (RibbonTrailMesh + SHADER_TRAIL + shader_type particles), validado no Godot 4.7.2 Vulkan Forward+ (Projectile01/02, 0 erros); 110/110 + 2/2."
summary: "Lotes E6-E8 concluídos: E6 (4a346a6) adiciona Mover + SCRIPT_CONTROLE unificado (delays, ends, velocity) e follow em web/godot_export.js; E7 (15bcf42) implementa trail3d Rota A via web/godot_export_trail.js (GPUParticles3D trail_enabled + RibbonTrailMesh + shader_type particles TRANSFORM=EMISSION_TRANSFORM + transform_align) e SHADER_TRAIL em web/godot_export_shader.js após auditoria checker-e7; E8 (32bf89f) valida Projectile01/02 no Godot 4.7.2 Vulkan Forward+ (0 erros/warnings) e adiciona regressão em tests/test_godot_export_trail.js."
keep_tokens:
  - 4a346a6
  - 15bcf42
  - 32bf89f
  - web/godot_export.js
  - web/godot_export_trail.js
  - web/godot_export_shader.js
  - web/godot_export_tscn.js
  - web/shell.html
  - tests/test_godot_export.js
  - tests/test_godot_export_trail.js
cites:
  - _rules/coding-standards.md
  - _rules/test-policy.md
  - decisions/0006-editor-web-importador-godot-servidor-shaders.md
cited_by: []
redaction_gate: clean [measured]
---

# Sessão 2026-11-22 (03): Exportador Godot 4.7.2 v2 — `motion`/`end`/`follow` e `trail3d` Rota A (`4a346a6`..`32bf89f`)

## 1. Resumo Executivo (Milestone Supersession Applied)

- **Lote E6 (`4a346a6`, `rota: js` inline):** `web/godot_export.js` passou a suportar `motion.velocity`, `end > start` e `follow` (`true`/`false`), criando o nó filho `Mover` (`Node3D`) para camadas móveis e unificando `delays`, `ends` (`emitting = false` + `visible = false`, paridade com `src/vfx_layer.h:8`) e `_physics_process` no `SCRIPT_CONTROLE`. Mutante isolado (`pai = "."`) morto (`1/1 fail`).
- **Lote E7 (`15bcf42`, `rota: gpu-cor` via swarm `maker-e7` + `checker-e7` em `Neon high` após limite temporário de cota do Codex CLI):**
  - Novo módulo `web/godot_export_trail.js` + `caminhoRes`/`curvaSub` centralizados em `web/godot_export_tscn.js` + `SHADER_TRAIL`/`gradiente1dSub`/`materialTrailSub` em `web/godot_export_shader.js` + `web/shell.html`.
  - Auditoria Read-Only `checker-e7` detectou 4 bloqueadores reais de Godot 4.7.2, todos corrigidos por `maker-e7`: `particle_trails` + `blend_mix` em `SHADER_TRAIL`, `process_material` via `shader_type particles` com `TRANSFORM = EMISSION_TRANSFORM;` em `start()`/`process()`, `transform_align` (`3` billboard / `2` velocity), `ColorRamp : repeat_disable` e `vec2(UV.y, UV.x) - TIME * Scroll` + `size = 2`. Mutantes isolados mortos (`trail_enabled = false` `2/5 fail`; remoção de `particle_trails` `1/5 fail`).
- **Lote E8 (`32bf89f`, `rota: visual`/`oraculo`):**
  - Validação real no **Godot 4.7.2.stable.official Vulkan Forward+** (zero plugins): `vfx_Projectile01.zip` (`23` camadas, `2` trilhas, `105` quadros, corte `end=90` + explosão `Impact/*` `start=90`, GPU `1.42 ms/frame`) e `vfx_Projectile02.zip` (`24` camadas, `2` trilhas, `35` quadros, GPU `1.31 ms/frame`), ambos com `exit = 0` e **`0` erros/warnings** em runtime/GDScript/shader `[measured]`.
  - Regressão ponta a ponta adicionada em `tests/test_godot_export_trail.js` (`6/6`).

## 2. Verificação & Portão Verde (`32bf89f`)

- `cmake --workflow --preset desktop`: `110/110` passed (`142.21s`) `[measured]`
- `cmake --workflow --preset web`: `2/2` passed (`5.54s`) `[measured]`
- `python tools/check_rules.py --explain`: `0 violações, 0 exceções usadas` `[measured]`
- `python tests/test_git_check.py`: `Ran 2 tests in 0.852s OK` `[measured]`
