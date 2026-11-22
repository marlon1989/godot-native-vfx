# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Breakpoint 3: panorama estável; tática em `task.md`, evidências em `.ai/sessions/` e histórico em `.ai/concepts/`.

## 1. Estado atual (v0.2.0-dev)

- **Produto:** Fases 0–6H, LOW A–D, T1–T4, AoE, Projectile 12/12, Sparks 6/6, Impactos Tardios 6/6, curl noise 4D, tira `O(N)`, LRU shaders, trail3d `scroll`/`dewiggle`, importador Godot endurecido, **exportador Godot 4.7.2 3D linear v2 100% nativo** (`.tscn` + `GDScript` `Mover`/`delays`/`ends` + `.gdshader` `godot_scroll`/`godot_dissolve`/`godot_trail` + `RibbonTrailMesh` + `.zip`), catraca `{}`, `-O2` e `27/27` `DESC-*` quitadas (`110/110` + `2/2`).
- **Stack:** C99 + raylib 6.2; desktop GL 3.3/GCC 16.2 (`RelWithDebInfo`); web WebGL2/emsdk 6.0.12; cJSON, CMake/Ninja, JS global e Python stdlib.
- **Repositório:** `master` em `32bf89f` (`4a346a6`..`32bf89f` exportador Godot v2 `motion`/`end`/`follow`/`trail3d` Rota A) `[measured]`.

## 2. Marcos e decisões consolidadas

- [x] **Exportador Godot 4.7.2 v2 (`0906a1e`..`32bf89f`):** `godot_export_{tscn,shader,trail,zip}.js` + `godot_export.js` (`Mover`/`delays`/`ends`/`velocity`, `RibbonTrailMesh`, `SHADER_TRAIL` `blend_mix`+`particle_trails`, `godot_scroll`/`godot_dissolve`, `nomeNoGodot` + `pai/nome`); validado no Godot 4.7.2 Forward+ (`Projectile01`/`02` `0` erros; `fogos_artificio_3d` 24 seeds `±2.7%`; round-trips `AoE01`/`Sparks01`/`Projectile01_Impact`) — `.ai/sessions/2026-11-22-03-compact-exportador-godot-v2-motion-trail3d.md`.
- [x] **Quitação total `DESC-001..DESC-027` (`27/27`, `4ba9346`):** `vfx_shutdown`, `layer_line` JSON, compilação síncrona, slider dinâmico, filtro uniforms, voo colisor, `one_shot`/`speed_random` 4D/`TIME`, câmera/reload/strip/glow e harness VM JS — `.ai/sessions/2026-11-21-04-compact-dividas-zeradas-27-27.md`.
- [x] **Curva/Import `.import` (`65fcc8f`), Catraca `{}` + `-O2` + LRU + trail3d (`1bfdea1`..`facce23`), Curl 4D + Tira `O(N)` (`20f682f`..`02bc5c5`), DAG 3D (`d83edae`), Fatiamento 500L (`5851cd3`):** detalhes em `.ai/sessions/README.md`.
- **Roteamento AA (v2.2.0 — 4 Baldes + `swarm`):** tabela completa em `CLAUDE.md` e `.ai/_rules/model-routing.md`.
- **Invariantes (ADRs `0004..0006`):** determinismo por seed/frame; tira `O(N)`; curl 4D; LRU preservando `__*` e ativo; `__vfx_trail_lin` (`vfx_shader_set_vs`, `u_uv_offset` `double`, ramo `srgb` direto); importador herda raiz de prefab e falha em `turbulence_initial_displacement != 0`.

## 3. Histórico e relações

- **v0.1.0:** `.ai/concepts/historico-e-decisoes.md`; **v0.2.0-dev:** `.ai/index.md` e `.ai/sessions/README.md`; gotchas: `.ai/gotchas/README.md`.
