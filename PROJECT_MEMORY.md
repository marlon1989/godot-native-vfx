# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Breakpoint 3: panorama estável; tática em `task.md`, evidências em `.ai/sessions/` e histórico em `.ai/concepts/`.

## 1. Estado atual (v0.1.0)

- **Produto:** Fases 0–6H, LOW A–D, T1–T4, AoE, Projectile 12/12, Sparks 6/6, Impactos Tardios 6/6, blindagem Web/WASM e parâmetros 3D no painel PASS.
- **Stack:** C99 + raylib 6.2; desktop GL 3.3/GCC 16.2; web WebGL2/emsdk 6.0.12; cJSON, CMake/Ninja, JS global e servidor Python stdlib.
- **Portão:** [measured] `5e98bf1` (Lote 2B): desktop 94/94 (406.00s), web 2/2 (3.25s), exit 0; check_rules 0 violações; test_git_check 2 OK (0.955s).
- **Repositório:** `master`, sem remoto; cabeça `5e98bf1` (Lote 2B), após `3781f4b` (compact Lote 2A) e `f32644b` (Lote 2A).

## 2. Marcos e decisões consolidadas

- **Lote 2B / Candidato 2B fechado (`5e98bf1`):** [measured] `colisao3d` extraído; `base *= 0.70` e subida abaixo do chão com mutantes mortos; APPROVE. Detalhes em `.ai/sessions/2026-11-15-01-lote-2b-colisao3d.md`.
- **Lote 2A / `R-H3-02` fechado (`f32644b`):** [measured] `trail3d` em linear usa conversão simples (`vfx_s2l_byte` em `color_ramp` e `red_as_alpha`, alinhado a `tex : source_color` de `trail_draw_pass.gdshader`), e `load_3d` ignora `.mips` quando `red=1` (achado BLOCK do `@checker` `gpt-6.1-sol xhigh`, corrigido inline com 2 REDs e mutante morto em `draw_trail3d`). Detalhes em `.ai/sessions/2026-11-14-02-lote-2a-trail3d-linear.md`.
- **Sincronia Lote 1 / Candidato 1 fechado:** [measured] `44641de` cobre as 7 chaves do schema, incluindo `screen`; `90282db` corrige arrays unitários no dispatch; `1d682ac` inclui os dois tipos 3D no JS e defaults válidos, com parser C como oráculo. Detalhes em `.ai/sessions/2026-11-14-01-compact-lote1-sincronia.md`.

- **Determinismo/parser:** ressimulação desde frame 0 em play/seek/loop/load/set_param; shader usa `elapsed`; parser recusa faixas inválidas e `start` fracionário.
- **Cor/3D:** sRGB→linear, HDR ÷8, tint até 65504 e glow Godot; `start > 0` não desenha inicialmente; `look`, `accelerate` e `damp` usam `curve_lerp`; textura linear com mipmaps em gama.
- **Fidelidade Godot 4.7.2:**
  - Impactos Tardios: 6/6 em 144 seeds, razões 0,964–1,004 em [0,85, 1,15], SE <= 2,89% nos quadros 20/25/30; 13/17 nós extintos; medidor com buffer estático.
  - Projectile: 12/12 em 96 seeds em [0,85, 1,15]; curvas Bézier e `.mips` canônico; `sizeof(VfxEffect)` = 216.880 bytes.
  - Sparks: 6/6 em 144 seeds em [0,85, 1,15], SE <= 5%; quad Gram-Schmidt por velocidade, ricochete e contato calibrados. AoE a–d fechado.
  - `dda867f`: `tests/run_paridade.py` e `tests/test_run_paridade.py` (4 testes) integram `run_paridade` e os três `paridade_*` ao CTest; política de portão atualizada; mutantes de `collide()`, `move()` e runner mortos.
  - `a2e7bc9`: `vfx_reseed(seed)` preserva recursos carregados; os três medidores carregam só na primeira seed. `tests/test_reseed.c` prova RGBA idêntico ao load limpo em quatro efeitos, frame 0, limpeza de erro e no-op sem efeito; 6 mutantes mortos isoladamente.
- **Web/Editor:** `8af9b0c` cobre 9 cenas/prefabs, timeline, mutação, 5 shaders e 100 recargas (heap 22.675.456 bytes); `22f6d17` blinda CSS/DOM 3D; `8836515` expõe partículas/trilhas 3D no schema/painel. Máquinas JS governadas por `efeitoDoPainel` (`2ee2ae1`).
- **Qualidade/Anti-Burn:** sem skip silencioso; fixtures LF/repo CRLF. `7787cf4`: `tools/dispatch.ps1` headless Claude + Codex, `advise.py --google 0`, `codex-cli >= 0.169.0`, `gpt-6.1-sol`; Hydrogen só UI/Antigravity. Failover em rate limit, auth e `model_not_found`; maker Fable medium e checker Fable high → Sol high em voo: APPROVE, nenhum achado.

## 3. Histórico e relações

- Fases 0–5: 02/03-11; 6A–6H/T1–T4: 03/04-11; fidelidade e costuras: 07–12-11; paridade/reseed e headless: 13-11-2026.
- Histórico: `.ai/concepts/historico-e-decisoes.md`; evidências atuais: `.ai/sessions/2026-11-14-01-compact-lote1-sincronia.md`.
- Gotchas em `.ai/gotchas/`: escapes Bash, load mantendo frame (usar seek 0), sincronia parser/CSS/SCHEMA/JS e restauro de mutante com mtime antigo.
