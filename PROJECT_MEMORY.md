# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Breakpoint 3: panorama estável; tática em `task.md`, evidências em `.ai/sessions/` e histórico em `.ai/concepts/`.

## 1. Estado atual (v0.2.0-dev)

- **Produto:** Fases 0–6H, LOW A–D, T1–T4, AoE, Projectile 12/12, Sparks 6/6, Impactos Tardios 6/6, curl noise 4D, tira `O(N)`, LRU shaders, trail3d `scroll`/`dewiggle`, importador Godot endurecido, catraca `{}`, preset `-O2` e **27/27 dívidas `DESC-*` quitadas** (`105/105` + `2/2`).
- **Stack:** C99 + raylib 6.2; desktop GL 3.3/GCC 16.2 (`RelWithDebInfo`); web WebGL2/emsdk 6.0.12; cJSON, CMake/Ninja, JS global e Python stdlib.
- **Repositório:** `master` limpo em `bc286ed` (quitação `4ba9346`, compact `3ee02f5`, `/reflect` `bc286ed`) `[measured]`.

## 2. Marcos e decisões consolidadas

- [x] **Quitação total `DESC-001..DESC-027` (`27/27` resolvidas):** `vfx_shutdown` (`DESC-003`), `layer_line` JSON (`DESC-009`), compilação síncrona sem `doisQuadros()` (`DESC-010`), faixa dinâmica slider (`DESC-011`), filtro de uniforms eliminados (`DESC-012`), voo físico via colisor no prefab (`DESC-016`), `one_shot` + `speed_random` 4D + `TIME` global (`DESC-017..019`), câmera/reload/strip/glow (`DESC-021..025`) e harness VM + stubs estritos JS (`DESC-026..027`) — `.ai/sessions/2026-11-21-04-compact-todas-dividas-quitadas.md`.

- [x] Editor Curva & Importador `.import` (`DESC-013`/`014`, `65fcc8f`) — eixo vertical dinâmico com zoom (`web/curva.js`) e resolução `res://.godot/imported/*` via `.import` (`web/godot_import.js`, `web/app.js`) — `.ai/sessions/2026-11-21-03-compact-desc013-014.md`.

- [x] Catraca `{}`, `-O2` & `DESC-004`/`008`/`015`/`020` (`1bfdea1`..`facce23`) — `-O2` + VFS AoE; LRU/pinning em `vfx_shader.c`; lotes 3/4 zeram comentários (`342+526`, baseline `{}`); trail3d `scroll` `double` + `dewiggle` UV/RGBA; importador raiz+displacement — `.ai/sessions/2026-11-21-02-compact-catraca-zerada-desc004-008-015-020.md`.
- [x] Curl Noise (`DESC-006`/`007`), Tira `O(N)` (`DESC-002`) & 2º lote `tests/` (`20f682f`..`02bc5c5`) — curl 4D + `strength` `[0.01, 20]`, captura `O(N)` e `22` testes 2D limpos — `.ai/sessions/2026-11-21-01-compact-desc006-007-002-tests-2d.md`.
- [x] Auditoria Comentários & `DESC-001`/`005` (`d1f12e1`), DAG 3D (`d83edae`), Fatiamento 500L (`5851cd3`) — `.ai/sessions/README.md`.
- **Roteamento AA (v2.2.0 — 4 Baldes + `swarm`):** Coordenador lê cotas vivas (`swarm models`) e despacha workers no modelo exato (`swarm add` / `dispatch.ps1`): `Neon low/medium/high` (`G>=35%`), `Orchestrator (Argon)` despacho puro ou `Opus 5.5 medium/high` inline se `G<35%` (teto `58 Eng`; auditoria `>=59 Eng` segue `Astra` $\leftrightarrow$ `Neon`); `Hydrogen low` `@scout`; Codex CLI `GPT-6.2 Sol high`/`Astra xhigh` (`CLAUDE.md`, `.ai/_rules/model-routing.md`).
- **Invariantes (ver ADRs `0004..0006`):** determinismo por seed/frame; tira `O(N)`; curl noise 4D; shaders LRU preservando `__*` e ativo; `__vfx_trail_lin` com `vfx_shader_set_vs` (`fragScale != 0.0`, `u_uv_offset` `double`, ramo `srgb` direto); importador herda raiz de prefab e falha em `turbulence_initial_displacement != 0`.

## 3. Histórico e relações

- **v0.1.0:** `.ai/concepts/historico-e-decisoes.md`; **v0.2.0-dev:** `.ai/index.md` e `.ai/sessions/README.md`; gotchas: `.ai/gotchas/README.md`.
