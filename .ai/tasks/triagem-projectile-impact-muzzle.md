# Triagem 3 Seeds — `vfx_Projectile01/02_Impact` e `vfx_Projectile01/02_Muzzle`

- **Base medida:** HEAD `cab4199` (`master`), Godot `4.7.2-stable` (`RunProjectile.gd`, `640×360`, 60 fps, fundo `(24, 24, 32)`, `q2, q5, q10, q18, q30, q45`) vs `dump_prefab.exe`, seeds `100007, 1200007, 2400007`.

## Resultados Observados
- **`vfx_Projectile01_Impact`:** `b15 r=0.891..1.071`, `flux_b r=0.931..1.037`, `rgb20 d <= 3.7`.
- **`vfx_Projectile01_Muzzle`:** `b15 r=0.915..1.115`, `flux_b r=0.992..1.009`, `d5 q18=0.979`, `rgb20 d=(7.9, 6.6, 3.2)` em `q5` (`<= 2.1` em `q10..q18`).
- **`vfx_Projectile02_Muzzle`:** `b15 r=0.956..1.038`, `flux_b r=0.997..1.001`, `d5 q18=0.994`, `rgb20 d <= 2.5`.
- **`vfx_Projectile02_Impact`:**
  - Com `RunProjectile.gd` atribuindo a mesma `seed` a todos os irmãos `GPUParticles3D`: `q2 b60 r=5.171`, `rgb20 d=(0.8, 8.0, 22.0)`, `q18 b15 r=2.009, d=(79.4, 1.8, 0.0)`, `q30 b15 r=2.579, d=(103.1, 11.8, 0.7)`.
  - Isolamento por camada mostrou `ImpactParticlesBright1` (`[4,4,4]`) e `ImpactParticlesBright2` (`[1.5,3,4.5]`) com parâmetros geométricos idênticos sobrepondo-se pixel a pixel no Godot (enquanto `vfx_layer_seed` separa por índice de camada).
  - Re-teste com seeds distintas por filho (`seed + idx * 1009`): `q2` (`b15 0.969`, `fb 0.989`, `d=(2.7, 0.2, 2.5)`), `q5` (`b15 0.924`, `b60 0.863`, `fb 0.943`, `d=(2.1, 0.6, 0.4)`), `q10` (`b15 0.910`, `b60 0.882`, `fb 0.976`, `d=(0.7, 1.0, 0.6)`), `q18` (`b15 0.880`, `b60 0.934`, `fb 0.993`, `d=(11.7, 0.7, 0.0)`), `q30` (`b15 0.961`, `b60 0.961`, `fb 1.000`, `d=(0.6, 0.7, 0.7)`). Ver gotcha [seed-identica-irmao-godot-oraculo.md](../gotchas/seed-identica-irmao-godot-oraculo.md).
