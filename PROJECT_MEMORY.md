# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Breakpoint 3: panorama estável; tática em `task.md`, evidências em `.ai/sessions/` e histórico em `.ai/concepts/`.

## 1. Estado atual (v0.2.0-dev)

- **Produto:** Fases 0–6H, LOW A–D, T1–T4, AoE, Projectile 12/12, Sparks 6/6, Impactos Tardios 6/6, curl noise 4D, tira `O(N)` + `vfx_capture_frames`, LRU shaders, trail3d `scroll`/`dewiggle`, importador Godot endurecido, **exportador Godot 4.7.2 3D linear v2 100% nativo** (`.tscn` + `GDScript` `Mover`/`delays`/`ends` + `.gdshader` `godot_scroll`/`godot_dissolve`/`godot_trail` + `RibbonTrailMesh` + `.zip`), portão paralelo CTest (`~150,9s` → `20,36s`), catraca `{}`, `-O2` e `27/27` `DESC-*` quitadas, fluxos de impacto (`bfd7b64`), projétil 3D (`349d2ad`), UX pré-piloto (`fab1933`), `ETag`/`If-Match` (`e3840d4`), degradação UI (`6fbdd50`) e captura sem aliasing (`5ff8771`).
- **Stack:** C99 + raylib 6.2; desktop GL 3.3/GCC 16.2 (`RelWithDebInfo`); web WebGL2/emsdk 6.0.12; cJSON, CMake/Ninja, JS global e Python stdlib.
- **Repositório:** `master` em `bff31c4` (`e3840d4`..`5ff8771` Lotes 1–3; `bff31c4` roteamento em 3 baldes sem Argon).

## 2. Marcos e decisões consolidadas

- [x] **Lotes 1–3 — Linearizability, Degradação UI e Impact Frame (`e3840d4`..`5ff8771`):** `ETag` SHA-256/`If-Match` sob `SAVE_LOCK` + `test_intercalacao_liveness.js`; `exibirErroRuntime()` em `acompanharQuadro()` + `test_degradacao_ui.js` + auditoria `vacuously true`; `vfx_capture_frames` + `quadrosComparacao` sem aliasing de `impact frame`; portão `117/117` + `2/2` (`[measured]`) — [sessão](.ai/sessions/2026-12-03-01-compact-lotes1-3-e-roteamento.md).
- [x] **UX pré-Piloto Impacto 3D (`fab1933`, `0c91070`):** `Criar variante` auto-abre `<nome>.json` sob `varianteEmVoo`, topo renomeado (`"Tira rápida"`, `"Exportar cena"`), CSS `#compararImpacto` escopado, `editarSemRemontar()` em `numero3d`/`frames`, `docs/piloto-impacto.md` atualizado (`115/115` + `2/2` `[measured]`) — [sessão](.ai/sessions/2026-12-01-01-compact-ux-pre-piloto-impacto.md).
- [x] **Marco 3 — Fluxo de projétil 3D (`349d2ad`):** preset linear 96q (`Clarão`, `Núcleo` local + `Rastro` `trail3d` `billboard: true` sob `Mover`, `Impacto` `[48,96)` em `x=4.8`), comparador duplo `12`/`8`, travas em voo/disco, `SHADER_TRAIL` sem `particle_trails`/`COLOR` (ADR `0007`), `RunMarcoProjetil.{gd,tscn}`, `115/115` + `2/2` (`[measured]`) — [sessão](.ai/sessions/2026-11-29-01-compact-marco-projetil.md).
- [x] **Marco 1 de impacto (`bfd7b64`):** preset 3D, variantes com criação exclusiva, comparação de três tiras e ZIP para jogo validado no Godot 4.7.2. Plano e evidências na [sessão](.ai/sessions/2026-11-27-01-compact-marco-impacto.md).

- [x] **Otimização do Portão (`70b8278`..`a80b9a9`):** CTest paralelo (`8/2`), `COST`, `poll_interval=0.01`, `glReadPixels`, split `reload_curto`/`longo`; `~150,9s` → `26,51s` (`111/111` + `2/2`) — `.ai/sessions/2026-11-22-04-compact-otimizacao-portao-testes.md`.
- [x] **Exportador Godot 4.7.2 v2 (`0906a1e`..`32bf89f`):** `godot_export_*.js`, `RibbonTrailMesh`, `SHADER_TRAIL`, validado no Godot 4.7.2 (`Projectile01`/`02`, `fogos_artificio_3d`) — `.ai/sessions/2026-11-22-03-compact-exportador-godot-v2-motion-trail3d.md`.
- [x] **Quitação `DESC-001..027` (`4ba9346`):** 27/27 dívidas quitadas — `.ai/sessions/2026-11-21-04-compact-dividas-zeradas-27-27.md`.
- [x] **Curva/Import `.import` (`65fcc8f`), Catraca `{}` + `-O2` + LRU + trail3d (`1bfdea1`..`facce23`), Curl 4D + Tira `O(N)` (`20f682f`..`02bc5c5`), DAG 3D (`d83edae`), Fatiamento 500L (`5851cd3`):** detalhes em `.ai/sessions/README.md`.
- **Roteamento AA (3 Baldes — Opção 2 Híbrida):** `CLAUDE.md` e `.ai/_rules/model-routing.md` (`Argon` removido; `tools/dispatch.ps1` para código/auditoria e Antigravity para coordenação leve/`visual`).
- **Invariantes (ADRs `0004..0006`):** determinismo por seed/frame; tira `O(N)`; curl 4D; LRU preservando `__*` e ativo; `__vfx_trail_lin` (`vfx_shader_set_vs`, `u_uv_offset` `double`, ramo `srgb` direto); importador herda raiz de prefab e falha em `turbulence_initial_displacement != 0`.

## 3. Histórico e relações

- **v0.1.0:** `.ai/concepts/historico-e-decisoes.md`; **v0.2.0-dev:** `.ai/index.md` e `.ai/sessions/README.md`; gotchas: `.ai/gotchas/README.md`.
