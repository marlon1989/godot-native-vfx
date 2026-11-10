# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Panorama arquitetural consolidado (`settled_first`) e marcos estáveis (Breakpoint 3 — atualizado apenas via `/compact`).
> O estado tático em voo e o `<verbatim_residue>` vivem em `task.md` (Breakpoint 4). Commits, portões por marco, histórico e todas as decisões técnicas estão em `.ai/concepts/historico-e-decisoes.md` (L2).

## 1. Estado Atual do Produto (v0.1.0)
- **Fase Vigente:** Fases 0–5, Fase 6 (6A–6G, demo do Godot em 3D), 6H (fidelidade de cor ao Godot 4.7.2), lotes LOW A–D, plano de testes T1–T4 e a workstream `costuras-maquinas-estado` (Lotes B a K, G0 a G5, F, S1, E1, M1, C2) concluídos.
- **Stack:** C99 + raylib 6.2 (desktop GL 3.3 com GCC 16.2 do w64devkit; web WebGL2 com emsdk 6.0.12), cJSON vendorizado, CMake + Ninja, página HTML com módulos JS globais (`web/*.js`), servidor Python stdlib (SSE, `PUT /vfx/<nome>.json`).
- **Portão:** `cmake --workflow --preset desktop && cmake --workflow --preset web`; regras de código: `python tools/check_rules.py`. Última medição registrada: [reported] desktop 80/80 exit 0, web 1/1 exit 0, check_rules 0 violações no Lote TX1 (`6356686`, rodada 3 do checker); [measured] desktop 79/79 em 2026-11-10 após reverter o BB1 (`task.md`).
- **Último commit de código:** `6356686` (Lote TX1). Último commit de memória: `c4f840f`.
- **Repositório:** branch `master`, sem remoto. Último commit de código `e098926` (C2). Lista completa de commits por lote em `.ai/concepts/historico-e-decisoes.md`.

## 2. Histórico de Marcos Entregues
- Fases 0–5 (2026-11-02/03), Fase 6A–6G (2026-11-03), LOW A–D, 6H e T1–T4 (2026-11-04), costuras de máquinas de estado (2026-11-07 a 2026-11-09). Detalhes, rodadas do checker e commits em `.ai/concepts/historico-e-decisoes.md` e em `.ai/sessions/`.

## 3. Decisões Consolidadas (resumo; lista completa no L2)
- **Determinismo:** simulação re-executada do frame 0 em play, seek, loop, load e set_param; tempo do shader vem de `elapsed`, nunca do relógio.
- **Parser não tolera valores fora de faixa** (float→int fora de faixa é UB em C); `start` fracionário recusado, o importador arredonda.
- **Cor:** modo linear só por efeito (`color_space: "linear"`); dupla conversão sRGB→linear como no Godot; HDR 3D dividido por 8 no vértice; teto do tint 65504; glow segue o Godot 4.7.2.
- **Referência = Godot real, sem cenário:** oráculo medido em `tests/fixtures/godot_ref/`, tolerâncias fixadas antes de medir; nunca regenerar para um teste passar. Partículas: 24 seeds espaçadas, área com limiar 60, tolerância 15%.
- **Testes:** sem skip silencioso (Node obrigatório, 77 só com `VFX_ALLOW_GL_SKIP`); fixtures em LF; `.vfx-check-waivers` só pelo usuário. Fim de linha do repo em CRLF (`.gitattributes`, E1).
- **Roteamento:** `.ai/_rules/model-routing.md`; o `/model` da conversa não muda subagentes.
- **Costuras são onde o checker mais bloqueia:** Windows (sockets, NTFS, `long` de 32 bits), estado global e memória do wasm.
- **Máquinas de `web/app.js`:** extraídas uma por lote, só movimento, com teste de caracterização antes (`edicao_viva.js`, `historico.js`, `fila.js`, `abertura.js`, `carga_shaders.js`). Corrige-se a costura, sem transformar em máquina explícita.
- **Abertura e fila:** `efeitoDoPainel` é o que o painel mostra; edição em voo é ignorada ou descartada (`documento`); restauro que falha remonta o painel; abertura encadeada recusada volta ao estado `a` (`.ai/decisions/0002-rollback-de-abertura-encadeada.md`).
- **Atraso de camada 3D (Lote A1, `2ede389`):** camada `particles3d` com `start > 0` não desenha no quadro do start; a simulação nasce nele. Motivo: o Godot 4.7.2 não desenha a idade 0 de emissão atrasada (`PlayParticleSystems.gd`); [measured] AoE01 q30 MAD 2,74 → 1,41. Ver `.ai/sessions/2026-11-09-03-lote-a1-quadro-do-start.md`.
- **Curvas 3D interpoladas (Lote A2, `4fee098`):** `look()` interpola escala, rampa e alfa entre amostras e aplica meio texel (Godot lê de textura de 256). [measured] GroundMarkBright ímpares 31–39: MAD antes 3,65 a 0,15 (q31 a q39), depois 0,05 a 0,40. Física, 2D, trails e `gradient_color` seguem na amostra mais próxima. Fechado em `8bd9dae`: baseline regravada com aprovação do usuário; testes de rampa de quatro canais e `curve_xyz` na idade; checker-critical APPROVE rodada 2; q37 (0,40) dispensado pelo usuário. Ver `task.md`.
- **Medição AoE × Godot (Lote MF1, `4fe5a3e`):** comparador com aritmética exata e critérios fixados antes de medir. b fechado; c e d abertos com lote de correção proposto (ver `task.md`, LEIAME).
- **Billboard de quad com `particles` (2026-11-10):** `draw_facing` (`src/vfx_3d.c`) passa o up do mundo ao `DrawBillboardPro`, e a quad achata no mergulho da câmera (ImpactFlare ~15% menor). Corrigir muda também os Projectile, que não têm referência do Godot; o lote BB1 foi descartado pelo usuário. Ver `task.md`, seção 2, item 1.
- **Textura de partícula 3D em linear (Lote TX1, `6356686`, 2026-11-10):** no material padrão em modo linear, a textura é filtrada já em linear, com mipmaps por média simples em gama (o Godot 4.7.2 usa textura sRGB). [measured] ImpactParticles q40 0,825 -> 1,001. Srgb, rastros e shaders do usuário ficam como antes. Risco aceito pelo usuário: Projectile01/02 também mudam, sem referência Godot. Ver `.ai/sessions/2026-11-10-02-lote-tx1-textura-linear.md`.
- **Gestos de canvas:** `pointercancel` desfaz o arrasto; contextmenu, cor e alfa no meio do arrasto o confirmam; `pointerdown` com arrasto ativo é ignorado.

## Relations
- `cites: [.ai/concepts/historico-e-decisoes.md]` — commits, portões, histórico e decisões completas.
- `cites: [.ai/gotchas/bash-heredoc-corrompe-escapes.md]` — editar código com Edit/Write, não heredoc.
- `cites: [.ai/gotchas/load-json-mantem-frame.md]` — `vfx_seek(0)` depois do load em testes.
