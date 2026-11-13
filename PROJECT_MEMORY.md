# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Panorama estável (Breakpoint 3), atualizado por `/compact`. Estado tático e resíduos literais ficam em `task.md`; detalhes e evidências vivem em `.ai/concepts/` e `.ai/sessions/`.

## 1. Estado atual (v0.1.0)

- **Produto:** Fases 0–6H, LOW A–D, T1–T4, fidelidade AoE, Projectile 12/12, VFX_Sparks 6/6, Impactos 3D Tardios 6/6, Blindagem Web/WASM (Lotes 1 e 2) e parâmetros 3D no painel PASS; física contínua `step_one` (`a6d9fd3`) e eixos Gram-Schmidt (`f2ff3c1`).
- **Stack:** C99 + raylib 6.2; desktop GL 3.3/GCC 16.2; web WebGL2/emsdk 6.0.12; cJSON; CMake/Ninja; módulos JS globais em `web/`; servidor Python stdlib.
- **Portão mais recente:** [measured] 2026-11-13, `32f8e46`: desktop 88/88, web 2/2, `check_rules.py` 0 violações e `test_git_check.py` OK, todos exit 0.
- **Repositório:** `master`, sem remoto. Cabeça `32f8e46` (esteira AA v5.0.1); schema 3D `8836515`; Web DOM/CSS 3D `22f6d17`; WASM estresse `8af9b0c`; Impactos 6/6 `6a0646f`; Sparks 6/6 `f2ff3c1`; Projectile `2ab6621`.

## 2. Marcos e decisões consolidadas

- **Determinismo/parser:** simulação reexecutada do frame 0 em play/seek/loop/load/set_param; shader usa `elapsed`; parser recusa faixas inválidas e `start` fracionário.
- **Cor e partículas 3D:** modo linear por efeito, sRGB→linear, HDR ÷8, teto tint 65504 e glow Godot 4.7.2; `start > 0` não desenha no quadro inicial; `look()`, `accelerate()` e `damp()` interpolam suavemente (`curve_lerp`); textura 3D linear é filtrada em linear com mipmaps em gama.
- **Fidelidade Godot 4.7.2:**
  - **Impactos 3D Tardios:** 6/6 medidas em 144 seeds dentro de [0,85, 1,15] (razões 0,964 a 1,004) com SE <= 2,89% nos quadros 20, 25 e 30; 13 dos 17 nós extintos; `medir_projectile_impact_late_runtime.c` com buffer estático e zero alocações.
  - **Projectile:** 12/12 medidas em 96 seeds dentro de [0,85, 1,15]; amostragem refinada de curvas Bézier e sidecar `.mips` canônico. `sizeof(VfxEffect)` permanece 216.880 bytes.
  - **VFX_Sparks:** 6/6 medidas em 144 seeds dentro de [0,85, 1,15] com SE <= 5%; eixos da quad `ex, ey` persistidos e alinhados via Gram-Schmidt por velocidade; limiar de ricochete Godot e contato calibrados.
  - **AoE:** AoE a–d fechado; normalização de escala e nascimento 3D alinhados.
- **WebAssembly & Editor Web:**
  - `test_wasm_estresse.js` (`8af9b0c`) valida os 9 prefabs/cenas 6g, timeline, mutação viva, reflexão dos 5 shaders e 100 ciclos de recarga com heap estável (`22.675.456` bytes).
  - `22f6d17` corrige o fundo CSS de `particles3d` e `trail3d` em `web/shell.html`, sincroniza `tests/test_exports.py` com os tipos de `src/vfx_json.c` e blinda `#fundo`, `#alvo` e `#capturar` em `tests/test_palco_tira.js`.
  - `8836515` expõe `particles3d` (16 caminhos) e `trail3d` (`life`, `length`) em `vfx_schema_json`, com `min <= max` nas 5 faixas; o painel apaga `length_seconds` ao editar `length`.
  - Máquinas `edicao_viva.js`, `historico.js`, `fila.js`, `abertura.js` e `carga_shaders.js` governadas por `efeitoDoPainel` (`2ee2ae1`).
- **Qualidade/Anti-Burn:** sem skip silencioso; fixtures LF e repo CRLF; Triunvirato headless via `tools/dispatch.ps1` (`32f8e46`, AA v5.0.1): `advise.py` roteia por papel/cotas (`Hydrogen`/`Fable`/`Sol`), preserva `xhigh`/`max` no Codex, aplica guarda anti-inversão no juiz e failover `fable->hydrogen->sol`; `Sonnet 5.5` obsoleto e `Argon`/`Gemini 3.8 Flash` fora de juiz/orquestração.

## 3. Histórico e relações

- Fases 0–5: 2026-11-02/03; 6A–6H e T1–T4: 2026-11-03/04; costuras e fidelidade: 2026-11-07 a 2026-11-12; N2/P1/R1/K2: 2026-11-10; Projectile 12/12, Sparks 6/6 e Impactos 6/6: 2026-11-11/12.
- `cites: [.ai/concepts/historico-e-decisoes.md]` — commits, portões e decisões completas.
- `cites: [.ai/sessions/]` — evidências por lote.
- `cites: [.ai/gotchas/bash-heredoc-corrompe-escapes.md]` — editar código com ferramenta de patch, não heredoc.
- `cites: [.ai/gotchas/load-json-mantem-frame.md]` — testes chamam `vfx_seek(0)` após load.
- `cites: [.ai/gotchas/sincronia-multi-camada-listas-manuais.md]` — tipo de camada novo cruza parser, CSS, `SCHEMA` e JS.
