# Memória Consolidada do Projeto (`PROJECT_MEMORY.md`)

> Panorama arquitetural consolidado (`settled_first`) e marcos estáveis (Breakpoint 3 — atualizado apenas via `/compact`).
> O estado tático em voo e o `<verbatim_residue>` vivem em `task.md` (Breakpoint 4).

## 1. Estado Atual do Produto (v0.1.0)
- **Fase Vigente:** Fases 0 a 5 entregues, commitadas e aprovadas; todo o `PLANO_VFX.md` está concluído. O próximo trabalho é decisão do usuário.
- **Stack:** C99 + raylib 6.2 da fonte em `C:/raylib/raylib` (desktop GL 3.3 com GCC 16.2 do w64devkit; web ES 3.0/WebGL2 com emsdk 6.0.12), cJSON v1.7.18 vendorizado em `third_party/cJSON/` (MIT), CMake + Ninja, página HTML com módulos JS globais (`web/*.js`), servidor Python (stdlib, SSE em `/events`, `PUT /vfx/<nome>.json` para salvar).
- **Portão Oficial de Testes:** `cmake --workflow --preset desktop && cmake --workflow --preset web` (`exit 0`); desktop com 24 testes no ctest, incluindo `node --test` (`web_js`) quando Node está no PATH.
- **Repositório:** branch `master`, sem remoto. Commits: `d707b4a` (Fase 0), `4880a32` (Fase 1), `220c9e4` (Fase 2), `6653fce` (ignora `graphify-out/`), `69ab1f9` (Fase 3), `e18d974` (Fase 4), `cc7fdbc`..`3f9fc45` (Fase 5).

## 2. Histórico de Marcos Entregues
- **[2026-11-02] Marco 0:** Memória ai-memory v3.2 inicializada a partir do `PLANO_VFX.md`.
- **[2026-11-02] Marco 1 — Fase 0:** sprite desenhado no desktop e na web (WebGL2); `vfx.h` com a API. Commit `d707b4a`. Registro em `.ai/sessions/2026-11-02-01-fase-0-base-web.md`.
- **[2026-11-02] Marco 2 — Fase 1:** flipbook e flash; JSON com erro por linha e campo; recarga ao vivo por SSE. Commit `4880a32`. Registro em `.ai/sessions/2026-11-02-02-fase-1-flipbook-flash.md`.
- **[2026-11-03] Marco 3 — Fase 2:** partículas com mínimo, máximo e curva; RNG xorshift32 com seed por camada; captura da tira de PNG; painel gerado pelo esquema. Commit `220c9e4`. Checker: BLOCK com 2 MEDIUM (curvas aceitas e ignoradas; OOM na captura web), APPROVE na rodada 2.
- **[2026-11-03] Marco 4 — Fase 3:** shaders com cabeçalho por plataforma, sliders das anotações e erro de compilação na tela. Commit `69ab1f9`. Checker: três rodadas até APPROVE.
- **[2026-11-03] Marco 5 — Fase 4:** timeline, editores de curva e gradiente, salvar pela página (botão "Salvar" apenas). Commit `e18d974`. Checker: BLOCK com 1 HIGH e 4 MEDIUM, APPROVE na rodada 2. Registro em `.ai/sessions/2026-11-03-01-fases-2-a-4.md`.
- **[2026-11-03] Marco 6 — Fase 5:** editor amigável (A), rastro (B), camada screen com shake e pós (C), efeitos impacto, aura e projétil (D), cada etapa com checker em APPROVE; depois, correções da tira e da aberração. Efeitos aprovados pelo usuário em `3f9fc45`. Registro em `.ai/sessions/2026-11-03-02-fase-5-rastros-tela.md`.

## 3. Decisões Consolidadas (sem ADR próprio ainda)
- **cJSON vendorizado** em `third_party/` (MIT, um único `.c`), fora do limite de 500 linhas por arquivo.
- **Parser não tolera valores fora de faixa:** `fps` em (0, 1000], `scale` > 0, `intensity` em [0, 10], `start` em [0, 1e6]. Motivo: conversão float→int/uchar fora de faixa é comportamento indefinido em C.
- **Recarga ao vivo por polling de mtime** (250 ms) no servidor, com SSE; no desktop, `GetFileModTime` a cada frame.
- **Testes de estado usam o efeito real:** asserções de "efeito antigo mantido" precisam falhar contra um mutante que zera o efeito (provado nesta fase).
- **Simulação de partículas re-executada do frame 0** em play, seek, loop, load e set_param; isso mantém a tira determinística por seed.
- **Erro de shader por slot, não global:** cada shader guarda o próprio erro de anotação e de compilação; `last_error` fica só para erros de JSON e parâmetro.
- **Tempo do shader vem de `elapsed` da camada,** nunca do relógio, para a tira ser reproduzível.
- **Objeto do efeito vive no JS na Fase 4:** edições estruturais reconstroem o JSON e chamam `vfx_load_json`; o fetch de shaders acontece antes, para o runtime não divergir da página.
- **Roteamento de subagentes:** `@maker` em `claude-haiku-5-5` e `@checker` em `claude-sonnet-5-5`, ambos com `effort: high`. Os arquivos ficam em `~/.claude/agents/` (globais). O `/model` da conversa não muda subagentes.
- **Costuras são onde o checker mais bloqueia:** plataforma Windows (RST ao fechar socket com corpo não lido, NTFS sem diferenciar maiúsculas, `long` de 32 bits), estado global compartilhado e limite de memória do wasm.

- **Editor em HTML/JS, não raygui** (Fase 5): o usuário preferiu melhorar a página a reescrever o editor.
- **Cópias de render texture sem mistura:** `rlSetBlendFactors(RL_ONE, RL_ZERO, RL_FUNC_ADD)` + `BLEND_CUSTOM`; `BLEND_ALPHA` eleva o alfa ao quadrado.
- **Tira do editor sobre o palco** (`vfx_capture_strip(every, 1)`): pós-processamento precisa de fundo opaco; com `on_stage = 0` a tira continua transparente. `vfxcore` depende de `stage`.

## Relations
- `cites: [.ai/gotchas/bash-heredoc-corrompe-escapes.md]` — editar código com Edit/Write, não heredoc.
- `cites: [.ai/gotchas/load-json-mantem-frame.md]` — `vfx_seek(0)` depois do load em testes.
