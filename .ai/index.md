# Mapa de Conhecimento (.ai/index.md — Tier L0/L1)

---
okf_version: "0.2"
---

<index_footer_rule id="1000">
REGRA DE RODAPÉ (#1000): Os resumos abaixo são apenas ponteiros L0 (<= 256 bytes). NUNCA tome decisões arquiteturais ou edite um subsistema confiando apenas no resumo de uma linha; abra e leia o arquivo completo (Tier L2) quando sua tarefa tocar naquele módulo.
</index_footer_rule>

## Regras Operacionais (`_rules/`)
- [`_rules/critical-constraint.md`](.ai/_rules/critical-constraint.md) — **L0:** Arquivos de texto no git são a fonte da verdade; mesmo `vfx.c` na web e no desktop; saída determinística por seed. (`enforced_by: none`)
- [`_rules/coding-standards.md`](.ai/_rules/coding-standards.md) — **L0:** C99 sem warnings, funções ≤ 30L, arquivos ≤ 500L, ≤ 4 parâmetros, early return. (`enforced_by: compiler-wx-and-linter`)
- [`_rules/test-policy.md`](.ai/_rules/test-policy.md) — **L0:** TDD Red-Green-Refactor, zero falso positivo, portão verde: workflows CMake `desktop` e `web`. (`enforced_by: test-gate`)
- [`_rules/model-routing.md`](.ai/_rules/model-routing.md) — **L0:** Dual-Engine sem Claude: Gemini 4 Neon/Hydrogen + Orchestrator Argon cond. (Antigravity) + Codex CLI (`gpt-6.2-sol`/`astra` via `dispatch.ps1`). (`enforced_by: none`)
- [`_rules/teto-do-bastao-ed185fde.md`](.ai/_rules/teto-do-bastao-ed185fde.md) — **L0:** Bastão (`PROJECT_MEMORY.md` + `task.md`) <= 8.000 chars e prefixo total <= 18.500 chars; lote fechado vira 1 linha. (`enforced_by: none`)
- [`_rules/tokensave-usage.md`](.ai/_rules/tokensave-usage.md) — **L0:** TokenSave só leitura no `@manager`/`@scout`; proibido `memory`, workers headless e `health`/`dead_code` via MCP `graph_root`. (`enforced_by: none`)

## Decisões (`decisions/`)
- [`decisions/0006-editor-web-importador-godot-servidor-shaders.md`](.ai/decisions/0006-editor-web-importador-godot-servidor-shaders.md) [evidence_count: 3] — **L0:** Editor: geração/documento e fila descartam respostas superadas; importador Godot falha alto; serve.py rejeita %2e e DOS; .fs sem #version.
- [`decisions/0005-pipeline-3d-e-parser-json.md`](.ai/decisions/0005-pipeline-3d-e-parser-json.md) [evidence_count: 3] — **L0:** 3D: HDR = vértice/8 (sRGB) ou u_hdr (linear, teto 65504); samplers desde a unidade 1; emissão como o Godot; defaults do parser.
- [`decisions/0004-runtime-c99-core.md`](.ai/decisions/0004-runtime-c99-core.md) [evidence_count: 3] — **L0:** Núcleo C99: estado = f(efeito, frame); erro por camadas; pós em RGBA16F com degradação; slots __* separados; glow do Godot 4.7.2.
- [`decisions/0003-triunvirato-automacao-headless-e-failover.md`](.ai/decisions/0003-triunvirato-automacao-headless-e-failover.md) [evidence_count: 14] — **L0:** Dual-Engine sem Claude: Antigravity (Gemini 4 Neon/Hydrogen + Argon cond.) + Codex CLI (GPT-6.2 Sol/Astra).
- [`decisions/0002-rollback-de-abertura-encadeada.md`](.ai/decisions/0002-rollback-de-abertura-encadeada.md) [evidence_count: 3] — **L0:** abrir(c) que falha sobre abrir(b)/irPara em voo volta ao estado a, anterior à cadeia.
- [`decisions/0001-stack-architecture.md`](.ai/decisions/0001-stack-architecture.md) [evidence_count: 4] — **L0:** Runtime em C + raylib compilado para WebAssembly, painéis HTML/JS e servidor local Python.
  - *Relations:* `causes: []` | `fixes: []` | `contradicts: []`
  - *Links:* `cites: [_rules/critical-constraint.md]` | `cited_by: []`
- [`tasks/issues-desculpas.md`](.ai/tasks/issues-desculpas.md) — **L0:** 0 abertas / 27 resolvidas (`DESC-001..DESC-027`) de 27 débitos: todas quitadas.

## Armadilhas (`gotchas/`)
- [`gotchas/falso-positivo-sem-mutante-morto.md`](.ai/gotchas/falso-positivo-sem-mutante-morto.md) — **L0:** Testes que passam de primeira sem mutante morto isolado são falsos positivos; exigir mutante. (`evidence_count: 9`)
- [`gotchas/sincronia-multi-camada-listas-manuais.md`](.ai/gotchas/sincronia-multi-camada-listas-manuais.md) — **L0:** Tipo de camada novo fica fora de CSS, `SCHEMA`, `TYPES` e JS; o teste deriva a lista de `src/vfx_json.c`. (`evidence_count: 2`)
- [`gotchas/escrita-apos-await-sem-guarda-de-geracao.md`](.ai/gotchas/escrita-apos-await-sem-guarda-de-geracao.md) — **L0:** escrita de estado depois de await precisa reconferir a geração; cada linha é um ponto de corrida. (`evidence_count: 4`)
- [`gotchas/load-json-mantem-frame.md`](.ai/gotchas/load-json-mantem-frame.md) — **L0:** vfx_load_json não volta ao frame 0; testes de GPU dependentes do tempo chamam vfx_seek(0) depois do load. (`evidence_count: 3`)
- [`gotchas/emscripten-glfw-window-keydown-ui.md`](.ai/gotchas/emscripten-glfw-window-keydown-ui.md) — **L0:** GLFW.onKeydown no Emscripten bloqueia Tab/Backspace em inputs e vaza `t`; filtrar capture listeners fora do canvas. (`evidence_count: 1`)
- [`gotchas/remontagem-painel-blur-no-tab-e-clique.md`](.ai/gotchas/remontagem-painel-blur-no-tab-e-clique.md) — **L0:** remontarPainel na microtask do blur/change engole Tab e cliques em summary; adiar enquanto cliqueAtivo/tabAtivo. (`evidence_count: 1`)
- **Catálogo completo (`14` armadilhas — oráculo, seed, tooling):** [Catálogo de armadilhas](.ai/gotchas/README.md).

## Sessões (`sessions/`)
- [`sessions/2026-11-21-04-compact-dividas-zeradas-27-27.md`](sessions/2026-11-21-04-compact-dividas-zeradas-27-27.md) — **L0:** Quitação `27/27` (`4ba9346`) + sincronia pós-`/reflect` (`bc286ed`); `105/105` desktop + `2/2` web.
- [`sessions/2026-11-21-04-compact-todas-dividas-quitadas.md`](sessions/2026-11-21-04-compact-todas-dividas-quitadas.md) — **L0:** Quitação integral `DESC-001..027` (`27/27` resolvidas; `105/105` desktop `181.86s` + `2/2` web `7.30s`).
- [`sessions/2026-11-21-03-compact-desc013-014.md`](sessions/2026-11-21-03-compact-desc013-014.md) — **L0:** `DESC-013` eixo dinâmico/zoom em `web/curva.js` + `DESC-014` resolução `.import` em `web/godot_import.js` (`65fcc8f`, `17/17` + `16/16` JS).
- [`sessions/2026-11-21-02-compact-catraca-zerada-desc004-008-015-020.md`](sessions/2026-11-21-02-compact-catraca-zerada-desc004-008-015-020.md) — **L0:** `-O2` + VFS AoE (`40a3ec5`), `DESC-004` (`ad6aaef`), `DESC-008` (`1d06934`), catraca `{}` (`3738692`), `DESC-015/020` (`facce23`, `104/104+2/2`).
- **Histórico completo (`2026-11-17`..`2026-11-21`):** [Arquivo de sessões](sessions/README.md) e [decisões](concepts/historico-e-decisoes.md).

## Procedimentos (`procedures/`)
- [`procedures/ciclo-lote-tdd-e-oraculo.md`](.ai/procedures/ciclo-lote-tdd-e-oraculo.md) — **L0:** Saída vermelha por mutante/reversão, portão em primeiro plano e oráculo Godot sem cenário com tolerância e teto de SE pré-fixados. (`evidence_count: 15`)

## Conceitos (`concepts/`)
- [`concepts/architecture-overview.md`](.ai/concepts/architecture-overview.md) — **L0:** Camadas de efeito, runtime wasm, painéis, servidor local e fases 0–5 do `PLANO_VFX.md`.
- [`concepts/historico-e-decisoes.md`](.ai/concepts/historico-e-decisoes.md) — **L0:** Commits, portões por marco, histórico das Fases 0–6H e T1–T4, fechamento da v0.1.0 e decisões técnicas (L2 do PROJECT_MEMORY).
