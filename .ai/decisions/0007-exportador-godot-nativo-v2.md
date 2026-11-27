---
type: Decision
title: "Exportador Godot 4.7.2 Nativo v2 (3D linear, motion/end/follow, trail3d Rota A e .zip)"
tier: semantic
applies_to: ["web/godot_export*.js", "tests/test_godot_export*.js"]
paths: ["web/godot_export.js", "web/godot_export_tscn.js", "web/godot_export_shader.js", "web/godot_export_trail.js", "web/godot_export_zip.js", "web/shell.html"]
enforced_by: none
abstract: "Exportador Godot 4.7.2 3D linear 100% nativo (zero plugins): Mover+GDScript (delays/ends/velocity), trail3d via RibbonTrailMesh+SHADER_TRAIL (particle_trails, blend_mix, TRANSFORM=EMISSION_TRANSFORM), shaders portados e .zip STORE determinístico."
summary: "Consolida os invariantes de arquitetura do Exportador Godot 4.7.2 v1+v2 (Lotes E1-E8, 0906a1e..32bf89f): serialização .tscn, curvas Variant::FLOAT, sanitização nomeNoGodot, hierarquia Mover, trail3d Rota A, shaders embutidos e empacotamento .zip validados no Godot 4.7.2 Vulkan Forward+."
evidence_count: 3
supporting_sessions: [2026-11-22-01, 2026-11-22-02, 2026-11-22-03]
valid_from: 2026-11-22T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
  similarity_candidate: []
cites: [decisions/0005-pipeline-3d-e-parser-json.md, decisions/0006-editor-web-importador-godot-servidor-shaders.md, gotchas/exportador-godot-invariantes-motor-real.md]
cited_by: []
---

# Exportador Godot 4.7.2 Nativo v2

## Status
Aceito (`0906a1e`..`32bf89f`, Lotes E1–E8). Validado no Godot 4.7.2 Vulkan Forward+ sem plugins externos (`fogos_artificio_3d` 24 seeds, round-trips `AoE01`/`VFX_Sparks01`/`Projectile01_Impact` e projéteis completos `vfx_Projectile01`/`vfx_Projectile02` com `0` erros/warnings).

## Decisão

### 1. Escopo, Serialização `.tscn` e Nomes (`godot_export_tscn.js`, `godot_export.js`)
- Exportação exclusiva para efeitos 3D `color_space: "linear"`, 100% nativa do Godot 4.7.2 (zero addons). Recursos fora do escopo falham alto.
- `Curve._data` usa `T.flut()` para garantir `Variant::FLOAT` no parser do Godot; `GPUParticles3D` sempre fixa `fixed_fps = 60`, `billboard_keep_scale = true` e `use_fixed_seed = true` quando há `seed`.
- `nomeNoGodot` substitui `[:/@."%]+` por `_` em `validarCamada`, falhando alto em colisão pós-sanitização ou colisão com `Mover`.
- `T.caminhoRes` centraliza resolução `res://` e coleta deduplicada de assets para o `.zip`.

### 2. Movimento, Corte e Hierarquia (`motion`, `end`, `follow`)
- Quando `efeito.motion.velocity` existe, cria-se `Mover` (`Node3D`, `parent="."`): camadas com `follow !== false` vão para `parent="Mover"`, e `follow === false` ficam em `parent="."` (estáticas no mundo).
- Um único `GDScript` embutido (`SCRIPT_CONTROLE`) na raiz unifica `@export var delays`, `ends` (`emitting = false` + `visible = false`, espelhando `src/vfx_layer.h:8`) e `velocity` (`$Mover.position += velocity * delta` em `_physics_process`).

### 3. Trilhas 3D — Rota A (`godot_export_trail.js`, `godot_export_shader.js`)
- `trail3d` exporta como `GPUParticles3D` nativo (`trail_enabled = true`, `trail_lifetime >= 0.01`, `local_coords = false`, `transform_align = 3` com `billboard: true` ou `2` caso contrário) + `RibbonTrailMesh` (`shape = 0`, `size = 2`, `sections`/`section_length`, `curve`).
- `process_material` usa `ShaderMaterial` (`shader_type particles;`) com `TRANSFORM = EMISSION_TRANSFORM;` em `start()` e `process()`, acompanhando `$Mover` em world space enquanto o ring buffer grava o rastro.
- `SHADER_TRAIL` declara `render_mode blend_mix, depth_draw_opaque, cull_disabled, unshaded;`, `ColorRamp : repeat_disable, hint_default_white` (`GradientTexture1D` com `use_hdr = true` em paradas HDR), amostra `MainTex` em `vec2(UV.y, UV.x) - TIME * Scroll` e grava `ALBEDO = ramp.rgb * tex_rgb; ALPHA = ramp.a * tex_a;` (sem `particle_trails` nem multiplicação por `COLOR`, pois em `RibbonTrailMesh` + `shader_type particles` `TRANSFORM = EMISSION_TRANSFORM;` no Godot 4.7.2 Forward+ AMD Radeon `particle_trails` zera o rastro mesmo com `COLOR = vec4(1.0)` em `start()`/`process()`).

### 4. Shaders Portados e Empacotamento `.zip` (`godot_export_shader.js`, `godot_export_zip.js`)
- `godot_scroll` e `godot_dissolve` viram `Shader` + `ShaderMaterial` embutidos (com `GradientTexture2D` e `INV_VIEW_MATRIX` para `billboard: "particles"`).
- `GodotExportZip` gera `.zip` STORE + CRC-32 determinístico zero-deps lendo assets de `Module.FS.readFile("/sprites/" + rel)` e rejeitando caminhos relativos inválidos (`..`).
