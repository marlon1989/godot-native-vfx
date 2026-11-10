# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Panorama arquitetural consolidado (`settled_first`) e marcos estáveis (Breakpoint 3 — atualizado apenas via `/compact`).
> O estado tático em voo e o `<verbatim_residue>` vivem em `task.md` (Breakpoint 4). Commits, portões por marco, histórico e todas as decisões técnicas estão em `.ai/concepts/historico-e-decisoes.md` (L2).

## 1. Estado Atual do Produto (v0.1.0)
- **Fase Vigente:** Fases 0–5, Fase 6 (6A–6G, demo do Godot em 3D), 6H (fidelidade de cor ao Godot 4.7.2), lotes LOW A–D, plano de testes T1–T4 e a workstream `costuras-maquinas-estado` (Lotes B a K, G0 a G5, F, S1, E1, M1, C2) concluídos.
- **Stack:** C99 + raylib 6.2 (desktop GL 3.3 com GCC 16.2 do w64devkit; web WebGL2 com emsdk 6.0.12), cJSON vendorizado, CMake + Ninja, página HTML com módulos JS globais (`web/*.js`), servidor Python stdlib (SSE, `PUT /vfx/<nome>.json`).
- **Portão:** `cmake --workflow --preset desktop && cmake --workflow --preset web`; regras: `python tools/check_rules.py`. Última medição (Lote S4): [measured] desktop 82/82 exit 0, web 1/1 exit 0, check_rules 0 violações.
- **Repositório:** branch `master`, sem remoto. Últimos commits: `fc21443` (Lote S4), `b4014b9` (sparks test), `83b75ca` (Lote 1.d), `6356686` (Lote TX1). Lista completa em `.ai/concepts/historico-e-decisoes.md`.

## 2. Histórico de Marcos Entregues
- Fases 0–5 (2026-11-02/03), Fase 6A–6G (2026-11-03), LOW A–D, 6H e T1–T4 (2026-11-04), costuras de máquinas de estado (2026-11-07 a 2026-11-09). Detalhes, rodadas do checker e commits em `.ai/concepts/historico-e-decisoes.md` e em `.ai/sessions/`.

## 3. Decisões Consolidadas (resumo L0; detalhes completos no L2 `.ai/concepts/historico-e-decisoes.md`)
- **Determinismo e Parser:** simulação re-executada do frame 0 em play/seek/loop/load/set_param; tempo de shader vem de `elapsed`; parser recusa valores fora de faixa e `start` fracionário.
- **Cor, Partículas 3D e Fidelidade Godot 4.7.2:** modo linear por efeito (`color_space: "linear"`, dupla conversão sRGB→linear, HDR ÷8 no vértice, teto tint 65504, glow Godot 4.7.2); camada `particles3d` com `start > 0` não desenha no quadro do start (`A1`); `look()` interpola escala, rampa e alfa com 0,5 texel (`A2`); textura 3D linear filtrada em linear com mipmaps em gama (`TX1`); subitens `a`–`d` do AoE fechados (24 seeds em `comparar_aoe.py`, tolerâncias fixadas antes de medir; `BB1` descartado por alterar Projectile sem referência).
- **Máquinas de `web/app.js` e Costuras:** extraídas por lote (`edicao_viva.js`, `historico.js`, `fila.js`, `abertura.js`, `carga_shaders.js`); `efeitoDoPainel` governa o painel; `documento` descarta edição na fila após abrir; `abrir(c)` recusada sobre `abrir(b)` volta ao estado `a`; `pointercancel` desfaz arrasto e contextmenu/cor/alfa confirmam.
- **Testes e Roteamento Anti-Burn:** sem skip silencioso; fixtures em LF e repo em CRLF; roteamento `Fable 5.2` + `GPT-6.1 Sol` + `Inline-First` + `@checker` estático em 1 turno (`.ai/_rules/model-routing.md`).

## Relations
- `cites: [.ai/concepts/historico-e-decisoes.md]` — commits, portões, histórico e decisões completas.
- `cites: [.ai/gotchas/bash-heredoc-corrompe-escapes.md]` — editar código com Edit/Write, não heredoc.
- `cites: [.ai/gotchas/load-json-mantem-frame.md]` — `vfx_seek(0)` depois do load em testes.
