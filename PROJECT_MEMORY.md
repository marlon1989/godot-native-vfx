# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Breakpoint 3: panorama estável; tática em `task.md`, evidências em `.ai/sessions/` e histórico em `.ai/concepts/`.

## 1. Estado atual (v0.2.0-dev)

- **Produto:** Fases 0–6H, LOW A–D, T1–T4, AoE, Projectile 12/12, Sparks 6/6, Impactos Tardios 6/6, blindagem Web/WASM e parâmetros 3D no painel PASS.
- **Stack:** C99 + raylib 6.2; desktop GL 3.3/GCC 16.2; web WebGL2/emsdk 6.0.12; cJSON, CMake/Ninja, JS global e servidor Python stdlib.
- **Portão:** [measured, fornecido] `task-168`: desktop `94/94 PASS` (`421.67s`), web `2/2 PASS` (`3.31s`), `check_rules` `0` violações, `test_git_check` `2 OK` (`0.906s` pre-commit; `0.943s` pós-commit); WASM/WebGL2 ANGLE/D3D11 passou.
- **Repositório:** HEAD `2a5d1fb`, após `05800ee` e `01ed303` (conferidos por `git log -n 4 --stat`). [measured, fornecido] `.claude/commands/` removido; pendência encerrada em `01ed303`; `graphify-out/` já ignorado em `.gitignore`.

## 2. Marcos e decisões consolidadas

- **v0.2.0 Lote 1 — C-H1-03 (`05800ee`):** [measured, fornecido] BLEND_ALPHA sobre +Inf medido em desktop/WebGL2; frente opaca preservada, sem NaN; `src/` intocado. Mutante isolado morto; checker APPROVE. Detalhes e ressalva SwiftShader no snapshot atual.
- **v0.2.0 Lote 2 — R-H1-04 (`2a5d1fb`):** [measured, fornecido] trail3d mantém bytes sRGB no vértice e converte color_ramp em float highp no shader linear; `VFX_INTERNAL_SLOTS=7`. Modo srgb e `use_red_as_alpha` (R-H3-02 em `src/vfx_3d.c`) intactos. RED e mutante isolado falharam; checker APPROVE com 2 Low opcionais.
- **Codex + Gemini + lean dispatch:** [measured] `f9215a6` remove Claude Code e consolida AA v5.0.1 (Antigravity Hydrogen/Argon condicional + Codex CLI Sol); 6 achados do BLOCK corrigidos. `073f9dc` ativa boot enxuto e diff inline; smoke `task-446`: `5.105` tokens em 1 passada. Detalhes em `.ai/sessions/2026-11-17-01-compact-esteira-codex-gemini.md`.
- **Lote 2D (`f977b81`):** [measured] limiar de ricochete, zero exato e cabeçalho corrigidos; 3 mutantes mortos, APPROVE sem achados; clamp defensivo mantido (R01). Detalhes em `.ai/sessions/2026-11-15-03-lote-2d-colisao3d-limiar.md`.
- **Lote 2A / `R-H3-02` (`f32644b`):** [measured] `trail3d` linear (`vfx_s2l_byte`) e `load_3d` ignora `.mips` com `red=1`; BLOCK do `@checker` corrigido inline. Detalhes em `.ai/sessions/2026-11-14-02-lote-2a-trail3d-linear.md`.

- **Determinismo/parser:** ressimulação desde frame 0 em play/seek/loop/load/set_param; shader usa `elapsed`; parser recusa faixas inválidas e `start` fracionário.
- **Cor/3D:** sRGB→linear, HDR ÷8, tint até 65504 e glow Godot; `start > 0` não desenha inicialmente; `look`, `accelerate` e `damp` usam `curve_lerp`; textura linear com mipmaps em gama.
- **Fidelidade Godot 4.7.2:**
  - Impactos Tardios: 6/6 em 144 seeds, razões 0,964–1,004 em [0,85, 1,15], SE <= 2,89% nos quadros 20/25/30; 13/17 nós extintos; medidor com buffer estático.
  - Projectile: 12/12 em 96 seeds em [0,85, 1,15]; curvas Bézier e `.mips` canônico; `sizeof(VfxEffect)` = 216.880 bytes.
  - Sparks: 6/6 em 144 seeds em [0,85, 1,15], SE <= 5%; quad Gram-Schmidt por velocidade, ricochete e contato calibrados. AoE a–d fechado.
  - **2026-11-13:** paridade integrada ao CTest (`dda867f`) e reseed preservando recursos (`a2e7bc9`); evidências em `.ai/sessions/2026-11-13-02-compact-paridade-reseed.md`.
- **Web/Editor:** `8af9b0c` cobre 9 cenas/prefabs, timeline, mutação, 5 shaders e 100 recargas (heap 22.675.456 bytes); `22f6d17` blinda CSS/DOM 3D; `8836515` expõe partículas/trilhas 3D no schema/painel. Máquinas JS governadas por `efeitoDoPainel` (`2ee2ae1`).
- **Qualidade/Anti-Burn:** sem skip silencioso; fixtures LF/repo CRLF. Headless/failover (`7787cf4`) e decisões de 2026-11-13 arquivados em `.ai/concepts/historico-e-decisoes.md`; roteamento vigente em `.ai/_rules/model-routing.md`.

## 3. Histórico e relações

- Fases 0–5: 02/03-11; 6A–6H/T1–T4: 03/04-11; fidelidade e costuras: 07–12-11; paridade/reseed e headless: 13-11-2026.
- Histórico: `.ai/concepts/historico-e-decisoes.md`; evidências atuais: `.ai/sessions/2026-11-17-02-compact-v020-hdr-c-h1-03-r-h1-04.md`.
- Gotchas em `.ai/gotchas/`: escapes Bash, load mantendo frame (usar seek 0), sincronia parser/CSS/SCHEMA/JS e restauro de mutante com mtime antigo.
