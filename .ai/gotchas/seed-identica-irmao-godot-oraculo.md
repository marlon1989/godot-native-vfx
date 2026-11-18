---
title: Atribuir a mesma seed fixa a irmãos GPUParticles3D no Godot faz camadas colidirem
evidence_count: 1
valid_from: 2026-11-18T00:00:00Z
valid_to: null
cites: [.ai/tasks/triagem-projectile-impact-muzzle.md, tools/godot_ref/RunProjectile.gd]
---

# Atribuir a mesma seed fixa a irmãos GPUParticles3D no Godot faz camadas colidirem

Em prefabs com múltiplos `GPUParticles3D` irmãos de geometria idêntica (emissão, velocidade, escala e turbulência), atribuir `ps.seed = seed` igual em todos faz o Godot gerar exatamente as mesmas partículas nos mesmos pixels, enquanto o runtime sorteia por `vfx_layer_seed(effect_seed, layer)`.

**Why:** Em `vfx_Projectile02_Impact` (`ImpactParticlesBright1 [4,4,4]` + `ImpactParticlesBright2 [1.5,3,4.5]`), `RunProjectile.gd` produziu falso alarme severo (`q2 b60 r=5.171`, `rgb20 d=(0.8,8.0,22.0)`, `q18 b15 r=2.009`, `d=(79.4,1.8,0.0)`). Ao usar `ps.seed = seed + idx * 1009` por filho, convergiu para `b15 0.880..0.969`, `flux_b 0.943..1.000` e `q2..q10 rgb20 d <= 2.7`.

**How to apply:** Ao construir ou auditar scripts de oráculo Godot multi-camada (especialmente com emissores gêmeos), derive uma seed distinta por índice do filho (ou isole camada a camada) antes de diagnosticar erro de cor/glow no runtime.
