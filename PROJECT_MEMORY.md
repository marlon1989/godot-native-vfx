# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Breakpoint 3: panorama estável; tática em `task.md`, evidências em `.ai/sessions/` e histórico em `.ai/concepts/`.

## 1. Estado atual (v0.2.0-dev)

- **Produto:** Fases 0–6H, LOW A–D, T1–T4, AoE, Projectile 12/12, Sparks 6/6, Impactos Tardios 6/6, blindagem Web/WASM e inspetor completo 2D `(x,y)`/`blend` + 3D/HDR PASS.
- **Stack:** C99 + raylib 6.2; desktop GL 3.3/GCC 16.2; web WebGL2/emsdk 6.0.12; cJSON, CMake/Ninja, JS global e servidor Python stdlib.
- **Repositório:** HEAD `d1f12e1` em `master` [measured, git].

## 2. Marcos e decisões consolidadas

- [x] Auditoria de Comentários, Catraca & `DESC-001`/`DESC-005` (`comment-audit-and-ratchet-v020`) — 66 arqs de produção (`src/`, `web/`, `server/`, `shaders/`) zerados (`-747` linhas líquidas; `7` `@range`/`@color` e `4` docstrings mantidos), ADRs `0004..0006`, regra `no-comments` em `tools/check_rules.py` + `.vfx-comment-baseline.json`, skill `/delete-comment` (regra 1-para-1), 1º lote `tests/` (`15` testes 3D, `-267` linhas, saldo `74` arqs/`1.049` comentários) e quitação TDD de `DESC-001` (`vfx_sheet_texture`) + `DESC-005` (`VFX_BB_FIXED_Y`) (`d1f12e1`, `102/102` desktop, `2/2` web) — `.ai/sessions/2026-11-20-01-compact-comment-audit-ratchet.md`.

- [x] Higiene TokenSave + DAG 3D (`higiene-tokensave-e-dag3d-v020`) — `graphify-out/` removido, `.tokensave` higienizado (`0` findings) e regra em `.ai/_rules/tokensave-usage.md` (`0374187`); `vfx_tex3d.{h,c}` extraído preservando `vfx_texture_linear.c`, `linear_mode` global removido e ciclo 3D zerado (`d83edae`, `100/100` desktop, `2/2` web) — `.ai/sessions/2026-11-19-01-compact-tokensave-dag3d.md`.
- [x] Fatiamento 500L + Calibração `Gemini 4 Neon` (`fatiamento-500l-e-neon-v020`) — 6 arquivos no teto fatiados para `<= 412L` (`5851cd3`, `99/99` desktop, `2/2` web, `0` violações) e `Gemini 4 Neon` (`AA v2.2.0`) integrado à esteira com gatilho `high` em C/shaders (`9a2b0d0`) — `.ai/sessions/2026-11-18-07-compact-fatiamento-500l-e-neon.md`.
- [x] QA Edge + Lotes 1–3 (`qa-edge-ui-e-paridade-editor-v020`) — `#erro`/`#tira`/foco, faixas min/max, `painel3d.js`, `(x, y)`/`blend` 2D, blindagem GLFW/Tab/polimentos e `vfx/fogos_artificio.json` — `84a32c7`..`d664493` — `.ai/sessions/2026-11-18-06-compact-qa-edge-ui-lotes-1-3.md`.
- [x] Auditoria pós-Lote 4 (`auditoria-oraculo-demo-v020`) — `VFX_Sparks`, `AoE01` (`33/33`), triagem `Impact`/`Muzzle` e gotchas — `c9a8e69` — `.ai/sessions/2026-11-18-05-compact-oraculo-sparks-aoe01-gotchas.md`.
- **Roteamento AA (v2.2.0):** `Gemini 4 Neon` (`low`/`medium` UI/visual/orquestração, `high` em C/shaders e auditoria cruzada `65 Eng`/`54 Omni`, `xhigh` oráculo `67 Eng`/`55 Omni`), `Hydrogen low` `@scout`, `GPT-6.2 Sol high` rotina/`/compact` e `GPT-6.2 Astra xhigh` crítico C99. Regras em `CLAUDE.md` e `.ai/_rules/model-routing.md`.

- **Determinismo/parser:** ressimulação desde frame 0 em play/seek/loop/load/set_param; shader usa `elapsed`; parser recusa faixas inválidas e `start` fracionário.
- **Cor/3D:** sRGB→linear, HDR ÷8, tint até 65504 e glow Godot; `start > 0` não desenha inicialmente; `look`/`accelerate`/`damp` via `curve_lerp`; textura linear RGBA16F com mipmaps em gama.
- **Fidelidade Godot 4.7.2 (`v0.1.0`):** Impactos Tardios 6/6 (`144` seeds, `SE <= 2,89%`), Projectile 12/12 (`96` seeds, `sizeof(VfxEffect)=216.880B`), Sparks 6/6 (`144` seeds, `SE <= 5%`), AoE a–d fechados.
- **Web/Editor & Qualidade:** `8af9b0c` (9 cenas, 100 recargas), `22f6d17` (CSS/DOM 3D), `8836515` (schema 3D), `efeitoDoPainel` (`2ee2ae1`); zero skip silencioso; fixtures LF/repo CRLF.

## 3. Histórico e relações

- **v0.1.0:** histórico em `.ai/concepts/historico-e-decisoes.md`.
- **v0.2.0-dev:** `.ai/index.md` aponta para as sessões de C-H1-03, R-H1-04, R-H3-02, DT-1–DT-4, esteira AA e Lotes 1–4 de paridade.
- Gotchas em `.ai/gotchas/`: escapes Bash, load mantendo frame (usar seek 0), sincronia parser/CSS/SCHEMA/JS e restauro de mutante com mtime antigo.
