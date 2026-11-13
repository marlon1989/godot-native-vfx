---
okf_version: "0.2"
---

# Mapa de Conhecimento (.ai/index.md — Tier L0/L1)

<index_footer_rule id="1000">
REGRA DE RODAPÉ (#1000): Os resumos abaixo são apenas ponteiros L0 (<= 256 bytes). NUNCA tome decisões arquiteturais ou edite um subsistema confiando apenas no resumo de uma linha; abra e leia o arquivo completo (Tier L2) quando sua tarefa tocar naquele módulo.
</index_footer_rule>

## Regras Operacionais (`_rules/`)
- [`_rules/critical-constraint.md`](.ai/_rules/critical-constraint.md) — **L0:** Arquivos de texto no git são a fonte da verdade; mesmo `vfx.c` na web e no desktop; saída determinística por seed. (`enforced_by: none`)
- [`_rules/coding-standards.md`](.ai/_rules/coding-standards.md) — **L0:** C99 sem warnings, funções ≤ 30L, arquivos ≤ 500L, ≤ 4 parâmetros, early return. (`enforced_by: compiler-wx-and-linter`)
- [`_rules/test-policy.md`](.ai/_rules/test-policy.md) — **L0:** TDD Red-Green-Refactor, zero falso positivo, portão verde: workflows CMake `desktop` e `web`. (`enforced_by: test-gate`)
- [`_rules/model-routing.md`](.ai/_rules/model-routing.md) — **L0:** Cada passo leva `rota:`; `Inline-First` (<=2 arq), checker 1 turno e tabela AA v5.0.1 (`Hydrogen` + `Fable 5.2` + `GPT-6.1 Sol`) anti-inversão. (`enforced_by: none`)
- [`_rules/teto-do-bastao-ed185fde.md`](.ai/_rules/teto-do-bastao-ed185fde.md) — **L0:** Bastão (`PROJECT_MEMORY.md` + `task.md`) <= 8.000 chars e prefixo total <= 18.500 chars; lote fechado vira 1 linha. (`enforced_by: none`)

## Decisões (`decisions/`)
- [`decisions/0003-triunvirato-automacao-headless-e-failover.md`](.ai/decisions/0003-triunvirato-automacao-headless-e-failover.md) [evidence_count: 12] — **L0:** Despacho headless via tools/dispatch.ps1 (Claude/Codex/Gemini) com advise.py, anti-inversão e failover em rate limit.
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

## Sessões (`sessions/`)
- **Sessões anteriores (Fases 0–6H, Lotes B–K, N2, P1, R1, K2, Projectile, Sparks e compacts em `.ai/sessions/`):** ver `sessions/README.md` e `concepts/historico-e-decisoes.md`.
- [`sessions/2026-11-13-01-compact-routing-aa-v5.md`](.ai/sessions/2026-11-13-01-compact-routing-aa-v5.md) — **L0:** Compact esteira AA v5.0.1 (`32f8e46`): `advise.py` + `dispatch.ps1` (`Hydrogen`/`Fable`/`Sol`), anti-inversão e portão 88/88 + 2/2 PASS.
- [`sessions/2026-11-12-09-reflect-fechamento-v0-1-0.md`](.ai/sessions/2026-11-12-09-reflect-fechamento-v0-1-0.md) — **L0:** /reflect de fechamento da v0.1.0: evidências de 0003, roteamento, mutante e ciclo; gotcha de sincronia multi-camada.
- [`sessions/2026-11-12-08-lote-schema-3d-painel.md`](.ai/sessions/2026-11-12-08-lote-schema-3d-painel.md) — **L0:** Schema 3D `8836515`: `particles3d` e `trail3d` em `vfx_schema_json` e no painel; 3 mutantes mortos.
- [`sessions/2026-11-12-07-lote-blindagem-web-dom-css3d.md`](.ai/sessions/2026-11-12-07-lote-blindagem-web-dom-css3d.md) — **L0:** Lote 2 Web `22f6d17`: correção CSS 3D (`particles3d`/`trail3d`), invariante em `test_exports.py` e `test_palco_tira.js`.
- [`sessions/2026-11-12-06-lote-blindagem-web-wasm.md`](.ai/sessions/2026-11-12-06-lote-blindagem-web-wasm.md) — **L0:** Lote 1 WASM `8af9b0c`: `test_wasm_estresse.js` com 100 ciclos e heap estável (`22.675.456` bytes).
- [`sessions/2026-11-12-04-lote-impactos-runtime-comparador.md`](.ai/sessions/2026-11-12-04-lote-impactos-runtime-comparador.md) — **L0:** Paridade 6/6 Impactos `6a0646f`: runtime C99 e comparador estrito em [0.85, 1.15].
- [`sessions/2026-11-12-03-lote-impactos-oraculo-tardio-144.md`](.ai/sessions/2026-11-12-03-lote-impactos-oraculo-tardio-144.md) — **L0:** Oráculo Impactos `e96962c`: 144 seeds, diagnóstico 13 nós extintos e SE <= 2.89%.

## Procedimentos (`procedures/`)
- [`procedures/ciclo-lote-tdd-e-oraculo.md`](.ai/procedures/ciclo-lote-tdd-e-oraculo.md) — **L0:** Saída vermelha por mutante/reversão, portão em primeiro plano e oráculo Godot sem cenário com tolerância e teto de SE pré-fixados. (`evidence_count: 15`)

## Conceitos (`concepts/`)
- [`concepts/architecture-overview.md`](.ai/concepts/architecture-overview.md) — **L0:** Camadas de efeito, runtime wasm, painéis, servidor local e fases 0–5 do `PLANO_VFX.md`.
- [`concepts/historico-e-decisoes.md`](.ai/concepts/historico-e-decisoes.md) — **L0:** Commits, portões por marco, histórico das Fases 0–6H e T1–T4, fechamento da v0.1.0 e decisões técnicas (L2 do PROJECT_MEMORY).
