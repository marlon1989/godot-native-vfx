---
type: Gotcha
title: "Testes JS unitários de .tscn não pegam bloqueadores de runtime do Godot 4.7.2"
tier: semantic
applies_to: ["web/godot_export*.js", "tests/test_godot_export*.js"]
paths: ["web/godot_export.js", "web/godot_export_shader.js", "web/godot_export_trail.js"]
enforced_by: none
abstract: "Testes JS de texto .tscn passam mesmo com shader/material quebrado no Godot 4.7.2 (particle_trails, TRANSFORM=EMISSION_TRANSFORM, transform_align, Variant::FLOAT); validar no motor real Vulkan Forward+."
summary: "Evidenciado em Lotes E1-E4 (2026-11-22-01) e Lote E7-E8 (2026-11-22-03): serialização .tscn verde em Node não detecta contratos de motor (Curve._data float, particle_trails, shader_type particles, transform_align, repeat_disable). Exige auditoria estática + render real godot.exe --write-movie."
evidence_count: 2
supporting_sessions: [2026-11-22-01, 2026-11-22-03]
valid_from: 2026-11-22T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites: [decisions/0007-exportador-godot-nativo-v2.md]
cited_by: []
---

# Testes JS unitários de `.tscn` não pegam bloqueadores de runtime do Godot 4.7.2

## Sintoma
Testes Node (`tests/test_godot_export*.js`) passam `100%` com mutantes mortos, mas a cena exportada falha ou renderiza invisível ao abrir no Godot 4.7.2 real.

## Causas observadas
- **`Curve._data` sem decimal (`2026-11-22-01`):** inteiros literais viram `Variant::INT` no parser do Godot em vez de `Variant::FLOAT`; exigir `T.flut()`.
- **`RibbonTrailMesh` com `particle_trails` + `COLOR` (`2026-11-27`):** `ShaderMaterial` em `RibbonTrailMesh` com `shader_type particles` (`TRANSFORM = EMISSION_TRANSFORM;`) no Godot 4.7.2 Forward+ renderiza invisível se usar `render_mode ..., particle_trails;` ou multiplicar por `COLOR`; remover `particle_trails` e `COLOR` e usar `billboard: true` (`transform_align = 3`) quando alinhado à câmera.
- **Partícula congelada na origem (`2026-11-22-03`):** `ParticleProcessMaterial` com velocidade `0` + `local_coords = false` + `amount = 1` não segue `$Mover`; exige `shader_type particles` com `TRANSFORM = EMISSION_TRANSFORM;`.
- **Orientação e wrap (`2026-11-22-03`):** `RibbonTrailMesh` sem `transform_align` colapsa de perfil, tem comprimento em `UV.y` (rotacionado 90° em relação ao `GPUTrail3D`) e exige `repeat_disable` em `ColorRamp`.

## Como evitar
Sempre fechar lotes novos do exportador com: (1) auditoria Read-Only focada nos contratos de runtime do Godot 4.7.2, e (2) `--import` + `--write-movie` no binário oficial `4.7.2.stable.official` (Vulkan Forward+) com `0` erros/warnings e inspeção visual dos quadros gerados.
