# Mapa de Conhecimento (.ai/index.md — Tier L0/L1)

---
okf_version: "0.2"
---

<index_footer_rule id="1000">
REGRA DE RODAPÉ (#1000): Os resumos abaixo são apenas ponteiros L0 (<= 256 bytes). NUNCA tome decisões arquiteturais ou edite um subsistema confiando apenas no resumo de uma linha; abra e leia o arquivo completo (Tier L2) quando sua tarefa tocar naquele módulo.
</index_footer_rule>

## Regras Operacionais (`_rules/`)
- [critical-constraint.md](.ai/_rules/critical-constraint.md) — Texto no git é a verdade; mesmo `vfx.c` web/desktop; saída determinística por seed.
- [coding-standards.md](.ai/_rules/coding-standards.md) — C99 sem warnings, funções ≤ 30L, arquivos ≤ 500L, ≤ 4 params, early return. (`compiler-wx-and-linter`)
- [test-policy.md](.ai/_rules/test-policy.md) — TDD Red-Green-Refactor, zero falso positivo, portão verde: CMake `desktop` e `web`. (`test-gate`)
- [model-routing.md](.ai/_rules/model-routing.md) — 3 baldes (`Neon`/`Hydrogen`, `Opus 5.5` + Codex `Astra`/`Sol`), Opção 2 híbrida (`swarm` + `dispatch.ps1`).
- [teto-do-bastao-ed185fde.md](.ai/_rules/teto-do-bastao-ed185fde.md) — Bastão (`PROJECT_MEMORY.md` + `task.md`) ≤ 8.000 chars; prefixo total ≤ 18.500 chars.
- [tokensave-usage.md](.ai/_rules/tokensave-usage.md) — TokenSave só leitura no `@manager`/`@scout`; proibido `memory`, headless e `health`/`dead_code`.

## Decisões (`decisions/`)
- [0007-exportador-godot-nativo-v2.md](.ai/decisions/0007-exportador-godot-nativo-v2.md) `[ev:3]` — Exportador Godot 4.7.2 v2 nativo: `Mover`+`GDScript`, `RibbonTrailMesh`+`SHADER_TRAIL`, shaders e `.zip`.
- [0006-editor-web-importador-godot-servidor-shaders.md](.ai/decisions/0006-editor-web-importador-godot-servidor-shaders.md) `[ev:6]` — Editor descarta respostas superadas; importador falha alto; `serve.py` rejeita `%2e`/DOS; `.fs` sem `#version`.
- [0005-pipeline-3d-e-parser-json.md](.ai/decisions/0005-pipeline-3d-e-parser-json.md) `[ev:3]` — 3D: HDR vértice/8 (sRGB) ou `u_hdr` (linear, teto 65504); samplers unidade 1+; emissão Godot; defaults parser.
- [0004-runtime-c99-core.md](.ai/decisions/0004-runtime-c99-core.md) `[ev:3]` — Núcleo C99: estado = f(efeito, frame); erro por camadas; pós RGBA16F; slots `__*`; glow Godot 4.7.2.
- [0003-triunvirato-automacao-headless-e-failover.md](.ai/decisions/0003-triunvirato-automacao-headless-e-failover.md) `[ev:15]` — 3 baldes (`Neon`/`Hydrogen`, `Opus 5.5` + Codex `Astra`/`Sol`) e roteamento `swarm`/`dispatch.ps1`.
- [0002-rollback-de-abertura-encadeada.md](.ai/decisions/0002-rollback-de-abertura-encadeada.md) `[ev:3]` — `abrir(c)` que falha sobre `abrir(b)`/`irPara` em voo volta ao estado `a`.
- [0001-stack-architecture.md](.ai/decisions/0001-stack-architecture.md) `[ev:4]` — Runtime C + raylib em WebAssembly, painéis HTML/JS e servidor local Python.
- [issues-desculpas.md](.ai/tasks/issues-desculpas.md) — `0` abertas / `27` resolvidas (`DESC-001..DESC-027`).

## Armadilhas (`gotchas/`)
- [falso-positivo-sem-mutante-morto.md](.ai/gotchas/falso-positivo-sem-mutante-morto.md) `[ev:9]` — Teste verde sem mutante morto isolado é falso positivo; exigir mutante.
- [sincronia-multi-camada-listas-manuais.md](.ai/gotchas/sincronia-multi-camada-listas-manuais.md) `[ev:2]` — Novo tipo de camada quebra listas manuais; teste deriva de `src/vfx_json.c`.
- [escrita-apos-await-sem-guarda-de-geracao.md](.ai/gotchas/escrita-apos-await-sem-guarda-de-geracao.md) `[ev:4]` — Escrita após `await` exige reconferir geração em cada linha.
- [load-json-mantem-frame.md](.ai/gotchas/load-json-mantem-frame.md) `[ev:3]` — `vfx_load_json` não volta ao frame 0; testes GPU chamam `vfx_seek(0)`.
- [emscripten-glfw-window-keydown-ui.md](.ai/gotchas/emscripten-glfw-window-keydown-ui.md) `[ev:1]` — `GLFW.onKeydown` bloqueia Tab/Backspace e vaza `t`; filtrar fora do canvas.
- [remontagem-painel-blur-no-tab-e-clique.md](.ai/gotchas/remontagem-painel-blur-no-tab-e-clique.md) `[ev:1]` — `remontarPainel` no blur/change engole Tab/clique; adiar com `cliqueAtivo`/`tabAtivo`.
- **Catálogo completo (`16` armadilhas — RNG, exportador Godot, oráculo, seed, tooling):** [gotchas/README.md](.ai/gotchas/README.md).

## Sessões (`sessions/`)
- [2026-12-04 · Redução segura de SLOC](sessions/2026-12-04-01-compact-reducao-sloc.md) — 311 SLOC a menos (3,27%); meta de 50% ficou a 4.441 linhas. Portão verde.
- [2026-12-03-01-compact-lotes1-3-e-roteamento.md](sessions/2026-12-03-01-compact-lotes1-3-e-roteamento.md) — Lotes 1–3 (`e3840d4`..`5ff8771`) + roteamento 3 baldes (`bff31c4`): ETag/If-Match, degradação UI, `vfx_capture_frames`, `117/117` + `2/2`.
- [2026-12-01-01-compact-ux-pre-piloto-impacto.md](sessions/2026-12-01-01-compact-ux-pre-piloto-impacto.md) — UX pré-Marco 2 (`fab1933`/`0c91070`): auto-abrir variante, rótulos topo, CSS comparador, `numero3d`/`frames`, `115/115` + `2/2`.
- [2026-11-29-01-compact-marco-projetil.md](sessions/2026-11-29-01-compact-marco-projetil.md) — Marco 3 (`349d2ad`): preset projétil 96q, comparador 12/8, fix `SHADER_TRAIL` Godot 4.7.2, `115/115` + `2/2`.
- [2026-11-27-01-compact-marco-impacto.md](sessions/2026-11-27-01-compact-marco-impacto.md) — Marco 1 (`bfd7b64`): preset, variantes, comparação e ZIP para jogo no Godot 4.7.2.
- [2026-11-22-04-compact-otimizacao-portao-testes.md](sessions/2026-11-22-04-compact-otimizacao-portao-testes.md) — Otimização do portão (`70b8278`..`a80b9a9`): CTest `8/2` jobs + `COST` + `glReadPixels` + `reload_curto`/`longo`, `~150,9s` → `26,51s` (`111/111` + `2/2`).
- [2026-11-22-03-compact-exportador-godot-v2-motion-trail3d.md](sessions/2026-11-22-03-compact-exportador-godot-v2-motion-trail3d.md) — Exportador Godot v2 Rota A (`4a346a6`..`32bf89f`): `motion`/`end`/`follow` + `trail3d` `RibbonTrailMesh`, validado no Godot 4.7.2 (`110/110` + `2/2`).
- **Histórico completo (`2026-11-17`..`2026-11-27`):** [sessions/README.md](sessions/README.md) e [historico-e-decisoes.md](concepts/historico-e-decisoes.md).

## Procedimentos (`procedures/`)
- [ciclo-lote-tdd-e-oraculo.md](.ai/procedures/ciclo-lote-tdd-e-oraculo.md) `[ev:15]` — Saída vermelha por mutante, portão em primeiro plano e oráculo Godot com tolerância/SE fixos.

## Conceitos (`concepts/`)
- [architecture-overview.md](.ai/concepts/architecture-overview.md) — Camadas de efeito, runtime wasm, painéis, servidor local e fases 0–5.
- [historico-e-decisoes.md](.ai/concepts/historico-e-decisoes.md) — Commits, portões, Fases 0–6H/T1–T4, v0.1.0 e decisões técnicas (L2 do `PROJECT_MEMORY`).
