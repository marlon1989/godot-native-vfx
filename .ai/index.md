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
- [`_rules/model-routing.md`](.ai/_rules/model-routing.md) — **L0:** Dual-Engine sem Claude: Gemini 4 Hydrogen + Orchestrator Argon condicional (Antigravity) + Codex CLI (`gpt-6.2-sol`/`astra` via `dispatch.ps1`) e anti-burn. (`enforced_by: none`)
- [`_rules/teto-do-bastao-ed185fde.md`](.ai/_rules/teto-do-bastao-ed185fde.md) — **L0:** Bastão (`PROJECT_MEMORY.md` + `task.md`) <= 8.000 chars e prefixo total <= 18.500 chars; lote fechado vira 1 linha. (`enforced_by: none`)

## Decisões (`decisions/`)
- [`decisions/0003-triunvirato-automacao-headless-e-failover.md`](.ai/decisions/0003-triunvirato-automacao-headless-e-failover.md) [evidence_count: 13] — **L0:** Dual-Engine sem Claude: Antigravity (Hydrogen + Orchestrator Argon cond.) + Codex CLI (GPT-6.2 Sol/Astra).
- [`decisions/0002-rollback-de-abertura-encadeada.md`](.ai/decisions/0002-rollback-de-abertura-encadeada.md) [evidence_count: 3] — **L0:** abrir(c) que falha sobre abrir(b)/irPara em voo volta ao estado a, anterior à cadeia.
- [`decisions/0001-stack-architecture.md`](.ai/decisions/0001-stack-architecture.md) [evidence_count: 4] — **L0:** Runtime em C + raylib compilado para WebAssembly, painéis HTML/JS e servidor local Python.
  - *Relations:* `causes: []` | `fixes: []` | `contradicts: []`
  - *Links:* `cites: [_rules/critical-constraint.md]` | `cited_by: []`

## Armadilhas (`gotchas/`)
- [`gotchas/falso-positivo-sem-mutante-morto.md`](.ai/gotchas/falso-positivo-sem-mutante-morto.md) — **L0:** Testes que passam de primeira sem mutante morto isolado são falsos positivos; exigir mutante. (`evidence_count: 9`)
- [`gotchas/sincronia-multi-camada-listas-manuais.md`](.ai/gotchas/sincronia-multi-camada-listas-manuais.md) — **L0:** Tipo de camada novo fica fora de CSS, `SCHEMA`, `TYPES` e JS; o teste deriva a lista de `src/vfx_json.c`. (`evidence_count: 2`)
- [`gotchas/escrita-apos-await-sem-guarda-de-geracao.md`](.ai/gotchas/escrita-apos-await-sem-guarda-de-geracao.md) — **L0:** escrita de estado depois de await precisa reconferir a geração; cada linha é um ponto de corrida. (`evidence_count: 4`)
- [`gotchas/preview-reuses-stale-server.md`](.ai/gotchas/preview-reuses-stale-server.md) — **L0:** preview_start reaproveita servidor antigo; após mudar serve.py, preview_stop + preview_start. (`evidence_count: 1`)
- [`gotchas/bash-heredoc-corrompe-escapes.md`](.ai/gotchas/bash-heredoc-corrompe-escapes.md) — **L0:** Bash tool perde `\n`, `\0` e `\\` em heredoc; editar com Edit/Write. (`evidence_count: 1`)
- [`gotchas/edit-write-cortam-espaco-final.md`](.ai/gotchas/edit-write-cortam-espaco-final.md) — **L0:** Edit/Write aparam espaço no fim da linha; mutante de espaço sobrando usa `printf` com append e confere os bytes. (`evidence_count: 1`)
- [`gotchas/graphify-nao-modela-variaveis.md`](.ai/gotchas/graphify-nao-modela-variaveis.md) — **L0:** graphify acha funções, não variáveis nem campos de estado; costura de estado se confirma lendo o arquivo. (`evidence_count: 2`)
- [`gotchas/load-json-mantem-frame.md`](.ai/gotchas/load-json-mantem-frame.md) — **L0:** vfx_load_json não volta ao frame 0; testes de GPU dependentes do tempo chamam vfx_seek(0) depois do load. (`evidence_count: 3`)
- [`gotchas/restauro-mutante-copy-item-mtime.md`](.ai/gotchas/restauro-mutante-copy-item-mtime.md) — **L0:** Copy-Item mantém a data antiga do backup; o build pula a recompilação. Depois de restaurar `src/`, `touch` antes do teste. (`evidence_count: 1`)
- [`gotchas/seed-identica-irmao-godot-oraculo.md`](.ai/gotchas/seed-identica-irmao-godot-oraculo.md) — **L0:** Mesma seed fixa em irmãos `GPUParticles3D` no Godot faz emissores idênticos colidirem pixel a pixel; variar por filho. (`evidence_count: 1`)
- [`gotchas/ablacao-remover-layers-desloca-seed.md`](.ai/gotchas/ablacao-remover-layers-desloca-seed.md) — **L0:** Deletar itens de `layers[]` em ablações desloca o índice de `vfx_layer_seed`; neutralizar mantendo posições. (`evidence_count: 1`)
- [`gotchas/emscripten-glfw-window-keydown-ui.md`](.ai/gotchas/emscripten-glfw-window-keydown-ui.md) — **L0:** GLFW.onKeydown no Emscripten bloqueia Tab/Backspace em inputs e vaza `t`; filtrar capture listeners fora do canvas. (`evidence_count: 1`)
- [`gotchas/remontagem-painel-blur-no-tab-e-clique.md`](.ai/gotchas/remontagem-painel-blur-no-tab-e-clique.md) — **L0:** remontarPainel na microtask do blur/change engole Tab e cliques em summary; adiar enquanto cliqueAtivo/tabAtivo. (`evidence_count: 1`)

## Sessões (`sessions/`)
- [`sessions/2026-11-18-06-compact-qa-edge-ui-lotes-1-3.md`](sessions/2026-11-18-06-compact-qa-edge-ui-lotes-1-3.md) — **L0:** QA Edge, blindagem GLFW/DOM (`07f1cb4`), Lotes 1–3 (`84a32c7`..`29e3e54`), `fogos_artificio` e polimentos (`4bdd679`).
- [`sessions/2026-11-18-05-compact-oraculo-sparks-aoe01-gotchas.md`](sessions/2026-11-18-05-compact-oraculo-sparks-aoe01-gotchas.md) — **L0:** Oráculo 24 seeds (`VFX_Sparks`, `AoE01`), triagem `Impact`/`Muzzle` e gotchas em `c9a8e69`.
- [`sessions/2026-11-18-04-compact-lote4-trail3d-priority.md`](sessions/2026-11-18-04-compact-lote4-trail3d-priority.md) — **L0:** Lote 4 `a232bc5`, ordem por `priority` para `trail3d` e `particles3d`. Oráculo de 24 seeds.
- [`sessions/2026-11-18-03-compact-lote3-trail3d-hdr.md`](sessions/2026-11-18-03-compact-lote3-trail3d-hdr.md) — **L0:** Lote 3 `68d6cfe`, `color_ramp` linear HDR em `trail3d`.
- [`sessions/2026-11-18-02-compact-lote2-beaminside.md`](sessions/2026-11-18-02-compact-lote2-beaminside.md) — **L0:** Lote 2 `c5fbe1c`, `BeamInside` sem gravidade. Paridade de `AoE02` em 24 seeds.
- [`sessions/2026-11-18-01-compact-lote1-shockwave-randomness.md`](sessions/2026-11-18-01-compact-lote1-shockwave-randomness.md) — **L0:** Lote 1 `a2a781b`, randomness determinístico em `ShockwaveRings`.
- [`sessions/2026-11-17-04-compact-dividas-tecnicas.md`](sessions/2026-11-17-04-compact-dividas-tecnicas.md) — **L0:** DT-1–DT-4 em `fd1c93a`.
- [`sessions/2026-11-17-03-compact-lote3-e-calibracao-62.md`](sessions/2026-11-17-03-compact-lote3-e-calibracao-62.md) — **L0:** `ad34a6d` (`R-H3-02`), esteira `67e6dc9` e AA `1dcecde`.
- [`sessions/2026-11-17-02-compact-v020-hdr-c-h1-03-r-h1-04.md`](sessions/2026-11-17-02-compact-v020-hdr-c-h1-03-r-h1-04.md) — **L0:** `05800ee` (`C-H1-03`), `2a5d1fb` (`R-H1-04`).
- [`sessions/2026-11-17-01-compact-esteira-codex-gemini.md`](sessions/2026-11-17-01-compact-esteira-codex-gemini.md) — **L0:** Codex+Gemini `f9215a6` e dispatch `073f9dc`.
- **Histórico:** [Arquivo de sessões](sessions/README.md) e [decisões](concepts/historico-e-decisoes.md).

## Procedimentos (`procedures/`)
- [`procedures/ciclo-lote-tdd-e-oraculo.md`](.ai/procedures/ciclo-lote-tdd-e-oraculo.md) — **L0:** Saída vermelha por mutante/reversão, portão em primeiro plano e oráculo Godot sem cenário com tolerância e teto de SE pré-fixados. (`evidence_count: 15`)

## Conceitos (`concepts/`)
- [`concepts/architecture-overview.md`](.ai/concepts/architecture-overview.md) — **L0:** Camadas de efeito, runtime wasm, painéis, servidor local e fases 0–5 do `PLANO_VFX.md`.
- [`concepts/historico-e-decisoes.md`](.ai/concepts/historico-e-decisoes.md) — **L0:** Commits, portões por marco, histórico das Fases 0–6H e T1–T4, fechamento da v0.1.0 e decisões técnicas (L2 do PROJECT_MEMORY).
