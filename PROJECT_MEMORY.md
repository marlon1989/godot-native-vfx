# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Panorama estável (Breakpoint 3), atualizado por `/compact`. Estado tático e resíduos literais ficam em `task.md`; detalhes e evidências vivem em `.ai/concepts/` e `.ai/sessions/`.

## 1. Estado atual (v0.1.0)

- **Produto:** Fases 0–6H, LOW A–D, T1–T4, fidelidade AoE e workstream `costuras-maquinas-estado` concluídas; Projectile Godot 4.7.2 com 12/12 medidas; física `step_one` contínua (`a6d9fd3`).
- **Stack:** C99 + raylib 6.2; desktop GL 3.3/GCC 16.2; web WebGL2/emsdk 6.0.12; cJSON; CMake/Ninja; módulos JS globais em `web/`; servidor Python stdlib.
- **Portão mais recente:** [measured] Física `step_one` (`a6d9fd3`): desktop 84/84, web 1/1 e `check_rules.py` com 0 violações, todos exit 0.
- **Repositório:** `master`, sem remoto. Cabeça `be6ada3`; implementação física `a6d9fd3`; JS `2ee2ae1`; Projectile `2ab6621`.

## 2. Marcos e decisões consolidadas

- **Determinismo/parser:** simulação reexecutada do frame 0 em play/seek/loop/load/set_param; shader usa `elapsed`; parser recusa faixas inválidas e `start` fracionário.
- **Cor e partículas 3D:** modo linear por efeito, sRGB→linear, HDR ÷8, teto tint 65504 e glow Godot 4.7.2; `start > 0` não desenha no quadro inicial; `look()`, `accelerate()` e `damp()` interpolam suavemente (`curve_lerp`); textura 3D linear é filtrada em linear com mipmaps em gama.
- **Fidelidade:** AoE a–d fechado. Projectile Godot 4.7.2: 12/12 medidas em 96 seeds dentro de [0,85, 1,15]; amostragem refinada de curvas Bézier captura picos de escala e sidecar `.mips` usa mipmaps canônicos do Godot. `sizeof(VfxEffect)` permanece 216.880 bytes. Em K2, checks LOW redundantes saíram de `linear_hdr`, mas a suíte linear continua matando M1–M4; composição WebGL de terceiro LOW sobre Inf segue sem cobertura específica.
- **Máquinas web:** `edicao_viva.js`, `historico.js`, `fila.js`, `abertura.js` e `carga_shaders.js` foram extraídos; `efeitoDoPainel` governa o painel. N2 protege edição viva e `emAbertura` concorrente; P1 valida índice/camada/shader antes de aplicar evento; R1 centraliza o harness dos testes de fila; `2ee2ae1` encapsula `descartarEdicaoViva()`, adiciona guarda de geração após shaders em `aplicar()` e isola refazer (`M1-c1`/`c2`).
- **Qualidade/Anti-Burn:** sem skip silencioso; fixtures LF e repo CRLF; roteamento Fable 5.2 + GPT-6.1 Sol, `Inline-First` e checker estático em 1 turno.

## 3. Histórico e relações

- Fases 0–5: 2026-11-02/03; 6A–6H e T1–T4: 2026-11-03/04; costuras e fidelidade: 2026-11-07 a 2026-11-10; N2/P1/R1/K2: 2026-11-10.
- `cites: [.ai/concepts/historico-e-decisoes.md]` — commits, portões e decisões completas.
- `cites: [.ai/sessions/]` — evidências por lote.
- `cites: [.ai/gotchas/bash-heredoc-corrompe-escapes.md]` — editar código com ferramenta de patch, não heredoc.
- `cites: [.ai/gotchas/load-json-mantem-frame.md]` — testes chamam `vfx_seek(0)` após load.
