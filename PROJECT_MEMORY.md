# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Breakpoint 3: panorama estável; tática em `task.md`, evidências em `.ai/sessions/` e histórico em `.ai/concepts/`.

## 1. Estado atual (v0.2.0-dev)

- **Produto:** Fases 0–6H, LOW A–D, T1–T4, AoE, Projectile 12/12, Sparks 6/6, Impactos Tardios 6/6, blindagem Web/WASM e parâmetros 3D no painel PASS.
- **Stack:** C99 + raylib 6.2; desktop GL 3.3/GCC 16.2; web WebGL2/emsdk 6.0.12; cJSON, CMake/Ninja, JS global e servidor Python stdlib.
- **Repositório:** HEAD `c5fbe1c` em `master` [measured, git].

## 2. Marcos e decisões consolidadas

- [x] Lote 2 (`paridade-projectile-beaminside-v020`) — gravidade zero em `BeamInside` sem `process_material` — `c5fbe1c` — detalhes em `.ai/sessions/2026-11-18-02-compact-lote2-beaminside.md`.
- [x] Lote 1 (`paridade-shockwave-randomness-v020`) — randomness determinístico por ciclo e slot em particles3d — `a2a781b` — detalhes em `.ai/sessions/2026-11-18-01-compact-lote1-shockwave-randomness.md`.
- **Dívidas técnicas DT-1–DT-4:** cobertura dos sete shaders internos, unidades 3D e contratos do painel/timeline, liberação de recursos da sonda WebGL2 e atualização das pendências documentadas. Evidências em `.ai/sessions/2026-11-17-04-compact-dividas-tecnicas.md`.
- **v0.2.0 Lote 1 — C-H1-03 (`05800ee`):** [measured, fornecido] BLEND_ALPHA sobre +Inf medido em desktop/WebGL2; frente opaca preservada, sem NaN; `src/` intocado. Mutante isolado morto; checker APPROVE. Detalhes e ressalva SwiftShader no snapshot dos Lotes 1 e 2.
- **v0.2.0 Lote 2 — R-H1-04 (`2a5d1fb`):** [measured, fornecido] trail3d mantém bytes sRGB no vértice e converte color_ramp em float highp no shader linear; `VFX_INTERNAL_SLOTS=7`. RED e mutante isolado falharam; checker APPROVE.
- **v0.2.0 Lote 3 — R-H3-02 (`ad34a6d`):** [measured, fornecido] `use_red_as_alpha` linear usa RGBA16F e `u_red_alpha` por camada após o envio do batch, ignora `.mips` e elimina `vfx_s2l_byte`. Checker APPROVE sem achados.
- **Roteamento AA 2026-11-17:** [measured, fornecido] `f9215a6`/`073f9dc` removeram Claude Code e ativaram boot enxuto (`5.105` tokens); `67e6dc9` trouxe GPT-6.2 Sol/Astra e Orchestrator Argon condicional; `1dcecde` calibrou AA 2026-11-17 (`Sol high` para rotina/`/compact`, `Astra` crítico/juiz/oráculo, `Omni >= 35` estrito, teto `67 Eng`). Regras em `CLAUDE.md` e `.ai/_rules/model-routing.md`.
- **v0.1.0 (base fechada em `.ai/concepts/historico-e-decisoes.md` e `.ai/sessions/`):** Fases 0–6H, Lotes B–K, 1A–1B (`44641de`, `1d682ac`), 2A–2D (`f32644b`..`f977b81`), paridade CTest (`dda867f`) e reseed (`a2e7bc9`).

- **Determinismo/parser:** ressimulação desde frame 0 em play/seek/loop/load/set_param; shader usa `elapsed`; parser recusa faixas inválidas e `start` fracionário.
- **Cor/3D:** sRGB→linear, HDR ÷8, tint até 65504 e glow Godot; `start > 0` não desenha inicialmente; `look`/`accelerate`/`damp` via `curve_lerp`; textura linear RGBA16F com mipmaps em gama.
- **Fidelidade Godot 4.7.2 (`v0.1.0`):** Impactos Tardios 6/6 (`144` seeds, `SE <= 2,89%`), Projectile 12/12 (`96` seeds, `sizeof(VfxEffect)=216.880B`), Sparks 6/6 (`144` seeds, `SE <= 5%`), AoE a–d fechados.
- **Web/Editor & Qualidade:** `8af9b0c` (9 cenas, 100 recargas), `22f6d17` (CSS/DOM 3D), `8836515` (schema 3D), `efeitoDoPainel` (`2ee2ae1`); zero skip silencioso; fixtures LF/repo CRLF.

## 3. Histórico e relações

- Fases 0–5: 02/03-11; 6A–6H/T1–T4: 03/04-11; fidelidade e costuras: 07–12-11; paridade/reseed e headless: 13-11-2026.
- Histórico: `.ai/concepts/historico-e-decisoes.md`. Evidências do Lote 3 e da esteira: `.ai/sessions/2026-11-17-03-compact-lote3-e-calibracao-62.md`. Lotes 1 e 2: `.ai/sessions/2026-11-17-02-compact-v020-hdr-c-h1-03-r-h1-04.md`.
- Gotchas em `.ai/gotchas/`: escapes Bash, load mantendo frame (usar seek 0), sincronia parser/CSS/SCHEMA/JS e restauro de mutante com mtime antigo.
