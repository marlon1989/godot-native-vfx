# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Breakpoint 3: panorama estável; tática em `task.md`, evidências em `.ai/sessions/` e histórico em `.ai/concepts/`.

## 1. Estado atual (v0.2.0-dev)

- **Produto:** Fases 0–6H, LOW A–D, T1–T4, AoE, Projectile 12/12, Sparks 6/6, Impactos Tardios 6/6, curl noise 4D Godot, tira `O(N)`, blindagem Web/WASM e inspetor 2D `(x,y)`/`blend` + 3D/HDR PASS.
- **Stack:** C99 + raylib 6.2; desktop GL 3.3/GCC 16.2; web WebGL2/emsdk 6.0.12; cJSON, CMake/Ninja, JS global e servidor Python stdlib.
- **Repositório:** HEAD `02bc5c5` em `master` [measured, git].

## 2. Marcos e decisões consolidadas

- [x] Curl Noise Godot (`DESC-006`/`007`), Tira `O(N)` (`DESC-002`) & 2º lote `tests/` (`20f682f`..`02bc5c5`) — `vfx_noise3d.{h,c}` porta `grad`/`noise` 4D + `curl_3d` + `strength` `[0.01, 20]` (sem `TAU`, RNG intacto, `3` linhas `baseline_srgb.txt` regravadas, `DESC-018..020`); `VfxTarget` + `vfx_capture_strip_with` `O(N)` corta `baseline6g` para `16,48s` (`13/13` idênticas); `22` testes 2D/playback limpos (`169` comentários, `-186L`, `DESC-021..023`, saldo `52` arqs / `880` comentários; `102/102` desktop `213,99s` + `2/2` web `3,33s`) — `.ai/sessions/2026-11-21-01-compact-desc006-007-002-tests-2d.md`.
- [x] Auditoria de Comentários, Catraca & `DESC-001`/`DESC-005` (`d1f12e1`) — `66` arqs de produção zerados (`-747L`), ADRs `0004..0006`, `no-comments` + `/delete-comment`, `15` testes 3D (`-267L`) e `DESC-001`/`DESC-005` fechadas (`102/102` + `2/2`) — `.ai/sessions/2026-11-20-01-compact-comment-audit-ratchet.md`.
- [x] Higiene TokenSave + DAG 3D (`0374187`, `d83edae`) — `graphify-out/` removido, `.tokensave` limpo, `vfx_tex3d.{h,c}` extraído e fim de `linear_mode` global (`100/100` + `2/2`) — `.ai/sessions/2026-11-19-01-compact-tokensave-dag3d.md`.
- [x] Fatiamento 500L + Calibração `Gemini 4 Neon` (`5851cd3`, `9a2b0d0`) — `6` arqs `<= 412L` (`99/99` + `2/2`) e `Neon` (`AA v2.2.0`) integrado com gatilho `high` em C/shaders — `.ai/sessions/2026-11-18-07-compact-fatiamento-500l-e-neon.md`.
- **Roteamento AA (v2.2.0):** `Gemini 4 Neon` (`low`/`medium` UI/visual/orquestração, `high` em C/shaders e auditoria cruzada `65 Eng`/`54 Omni`, `xhigh` oráculo `67 Eng`/`55 Omni`), `Hydrogen low` `@scout`, `GPT-6.2 Sol high` rotina/`/compact` e `GPT-6.2 Astra xhigh` crítico C99. Regras em `CLAUDE.md` e `.ai/_rules/model-routing.md`.

- **Determinismo/parser:** ressimulação desde frame 0 em play/seek/loop/load/set_param; captura de tira incremental `O(N)` com alvo explícito; shader usa `elapsed`; parser recusa faixas inválidas, `strength` fora de `[0.01, 20]` e `start` fracionário.
- **Cor/3D:** sRGB→linear, HDR ÷8, tint até 65504 e glow Godot; `start > 0` não desenha inicialmente; curl noise 4D Godot e `look`/`accelerate`/`damp` via `curve_lerp`; textura linear RGBA16F com mipmaps em gama.
- **Fidelidade Godot 4.7.2 (`v0.1.0`..`v0.2.0-dev`):** Impactos Tardios 6/6 (`144` seeds, `SE <= 2,89%`), Projectile 12/12 (`96` seeds, `sizeof(VfxEffect)=216.880B`), Sparks 6/6 (`144` seeds, `SE <= 5%`), AoE a–d fechados.
- **Web/Editor & Qualidade:** `8af9b0c` (9 cenas, 100 recargas), `22f6d17` (CSS/DOM 3D), `8836515` (schema 3D), `efeitoDoPainel` (`2ee2ae1`); zero skip silencioso; fixtures LF/repo CRLF.

## 3. Histórico e relações

- **v0.1.0:** histórico em `.ai/concepts/historico-e-decisoes.md`.
- **v0.2.0-dev:** `.ai/index.md` aponta para as sessões recentes; histórico completo (`2026-11-17`..`2026-11-20`) em `.ai/sessions/README.md`.
- Gotchas em `.ai/gotchas/`: escapes Bash, load mantendo frame (usar seek 0), sincronia parser/CSS/SCHEMA/JS e restauro de mutante com mtime antigo.
