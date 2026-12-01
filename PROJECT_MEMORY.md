# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Breakpoint 3: panorama estável; tática em `task.md`, evidências em `.ai/sessions/` e histórico em `.ai/concepts/`.

## 1. Estado atual (v0.2.0-dev)

- **Produto:** Fases 0–6H, LOW A–D, T1–T4, AoE, Projectile 12/12, Sparks 6/6, Impactos Tardios 6/6, curl noise 4D, tira `O(N)`, LRU shaders, trail3d `scroll`/`dewiggle`, importador Godot endurecido, **exportador Godot 4.7.2 3D linear v2 100% nativo** (`.tscn` + `GDScript` `Mover`/`delays`/`ends` + `.gdshader` `godot_scroll`/`godot_dissolve`/`godot_trail` + `RibbonTrailMesh` + `.zip`), portão paralelo CTest (`~150,9s` → `26,51s`), catraca `{}`, `-O2` e `27/27` `DESC-*` quitadas e fluxos de impacto (`bfd7b64`) e projétil 3D (`349d2ad`).
- **Stack:** C99 + raylib 6.2; desktop GL 3.3/GCC 16.2 (`RelWithDebInfo`); web WebGL2/emsdk 6.0.12; cJSON, CMake/Ninja, JS global e Python stdlib.
- **Repositório:** `master` em `01180d0` (`bea046d` compact Marcos 1/3 + `01180d0` travas Anti-Burn #4/#5 em `.ai/_rules/model-routing.md` e `CLAUDE.md`); lote UX pré-piloto Marco 2 pronto na working tree (`115/115` + `2/2`, pendente commit).

## 2. Marcos e decisões consolidadas

- [x] **UX pré-Piloto Impacto 3D (sobre `01180d0`, em working tree):** `Criar variante` auto-abre `<nome>.json` sob `varianteEmVoo` e limpa `#varianteCriada` ao trocar; topo renomeado (`"Tira rápida"`, `"Exportar cena"`); `#painel #compararImpacto > summary` e `#destinoImpacto` corrigidos sem quebrar `.particles3d`/`.trail3d`; `editarSemRemontar()` em `numero3d`/`frames`; `docs/designs/ux-pre-piloto-impacto-3d.md`; portão `115/115` + `2/2` (`[measured]`) — [sessão](.ai/sessions/2026-12-01-01-compact-ux-pre-piloto-impacto.md).
- [x] **Marco 3 — Fluxo de projétil 3D (`349d2ad`):** preset linear 96q (`Clarão`, `Núcleo` local + `Rastro` `trail3d` `billboard: true` sob `Mover`, `Impacto` `[48,96)` em `x=4.8`), comparador duplo `12`/`8`, travas em voo/disco, `SHADER_TRAIL` sem `particle_trails`/`COLOR` (ADR `0007`), `RunMarcoProjetil.{gd,tscn}`, `115/115` + `2/2` (`[measured]`) — [sessão](.ai/sessions/2026-11-29-01-compact-marco-projetil.md).
- [x] **Marco 1 de impacto (`bfd7b64`):** preset 3D, variantes com criação exclusiva, comparação de três tiras e ZIP para jogo validado no Godot 4.7.2. Plano e evidências na [sessão](.ai/sessions/2026-11-27-01-compact-marco-impacto.md).

- [x] **Otimização do Portão de Testes (`70b8278`..`a80b9a9`):** CTest paralelo (`8` jobs desktop / `2` web em `CMakePresets.json`), escalonamento `COST` em `CMakeLists.txt`, `poll_interval=0.01` em `test_serve.py`, `glReadPixels` em `medir_{projectile,sparks}_runtime.c`, reuso de `RenderTexture2D` em `test_baseline6g.c` e split `reload_curto`/`reload_longo` (`--antes 5|30`); workflow completo caiu de `~150,9s` para `26,51s` (`111/111` `20,60s` + `2/2` `2,10s`) — `.ai/sessions/2026-11-22-04-compact-otimizacao-portao-testes.md`.

- [x] **Exportador Godot 4.7.2 v2 (`0906a1e`..`32bf89f`):** `godot_export_{tscn,shader,trail,zip}.js` + `godot_export.js` (`Mover`/`delays`/`ends`/`velocity`, `RibbonTrailMesh`, `SHADER_TRAIL` `blend_mix`+`particle_trails`, `godot_scroll`/`godot_dissolve`, `nomeNoGodot` + `pai/nome`); validado no Godot 4.7.2 Forward+ (`Projectile01`/`02` `0` erros; `fogos_artificio_3d` 24 seeds `±2.7%`; round-trips `AoE01`/`Sparks01`/`Projectile01_Impact`) — `.ai/sessions/2026-11-22-03-compact-exportador-godot-v2-motion-trail3d.md`.
- [x] **Quitação total `DESC-001..DESC-027` (`27/27`, `4ba9346`):** `vfx_shutdown`, `layer_line` JSON, compilação síncrona, slider dinâmico, filtro uniforms, voo colisor, `one_shot`/`speed_random` 4D/`TIME`, câmera/reload/strip/glow e harness VM JS — `.ai/sessions/2026-11-21-04-compact-dividas-zeradas-27-27.md`.
- [x] **Curva/Import `.import` (`65fcc8f`), Catraca `{}` + `-O2` + LRU + trail3d (`1bfdea1`..`facce23`), Curl 4D + Tira `O(N)` (`20f682f`..`02bc5c5`), DAG 3D (`d83edae`), Fatiamento 500L (`5851cd3`):** detalhes em `.ai/sessions/README.md`.
- **Roteamento AA (v2.2.0 — 4 Baldes + `swarm`):** tabela completa em `CLAUDE.md` e `.ai/_rules/model-routing.md`.
- **Invariantes (ADRs `0004..0006`):** determinismo por seed/frame; tira `O(N)`; curl 4D; LRU preservando `__*` e ativo; `__vfx_trail_lin` (`vfx_shader_set_vs`, `u_uv_offset` `double`, ramo `srgb` direto); importador herda raiz de prefab e falha em `turbulence_initial_displacement != 0`.

## 3. Histórico e relações

- **v0.1.0:** `.ai/concepts/historico-e-decisoes.md`; **v0.2.0-dev:** `.ai/index.md` e `.ai/sessions/README.md`; gotchas: `.ai/gotchas/README.md`.
