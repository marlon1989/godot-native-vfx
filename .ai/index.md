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
- [`_rules/model-routing.md`](.ai/_rules/model-routing.md) — **L0:** Cada passo leva `rota:`; `Inline-First` (<=2 arq), checker estático em 1 turno e tabela Fable 5.2 + GPT-6.1 Sol. (`enforced_by: none`)
- [`_rules/teto-do-bastao-ed185fde.md`](.ai/_rules/teto-do-bastao-ed185fde.md) — **L0:** Bastão (`PROJECT_MEMORY.md` + `task.md`) <= 8.000 chars e prefixo total <= 18.500 chars; lote fechado vira 1 linha. (`enforced_by: none`)

## Decisões (`decisions/`)
- [`decisions/0002-rollback-de-abertura-encadeada.md`](.ai/decisions/0002-rollback-de-abertura-encadeada.md) [evidence_count: 3] — **L0:** abrir(c) que falha sobre abrir(b)/irPara em voo volta ao estado a, anterior à cadeia.
- [`decisions/0001-stack-architecture.md`](.ai/decisions/0001-stack-architecture.md) [evidence_count: 4] — **L0:** Runtime em C + raylib compilado para WebAssembly, painéis HTML/JS e servidor local Python.
  - *Relations:* `causes: []` | `fixes: []` | `contradicts: []`
  - *Links:* `cites: [_rules/critical-constraint.md]` | `cited_by: []`

## Armadilhas (`gotchas/`)
- [`gotchas/escrita-apos-await-sem-guarda-de-geracao.md`](.ai/gotchas/escrita-apos-await-sem-guarda-de-geracao.md) — **L0:** escrita de estado depois de await precisa reconferir a geração; cada linha é um ponto de corrida. (`evidence_count: 4`)
- [`gotchas/preview-reuses-stale-server.md`](.ai/gotchas/preview-reuses-stale-server.md) — **L0:** preview_start reaproveita servidor antigo; após mudar serve.py, preview_stop + preview_start. (`evidence_count: 1`)
- [`gotchas/bash-heredoc-corrompe-escapes.md`](.ai/gotchas/bash-heredoc-corrompe-escapes.md) — **L0:** Bash tool perde `\n`, `\0` e `\\` em heredoc; editar com Edit/Write. (`evidence_count: 1`)
- [`gotchas/edit-write-cortam-espaco-final.md`](.ai/gotchas/edit-write-cortam-espaco-final.md) — **L0:** Edit/Write aparam espaço no fim da linha; mutante de espaço sobrando usa `printf` com append e confere os bytes. (`evidence_count: 1`)
- [`gotchas/graphify-nao-modela-variaveis.md`](.ai/gotchas/graphify-nao-modela-variaveis.md) — **L0:** graphify acha funções, não variáveis nem campos de estado; costura de estado se confirma lendo o arquivo. (`evidence_count: 2`)
- [`gotchas/load-json-mantem-frame.md`](.ai/gotchas/load-json-mantem-frame.md) — **L0:** vfx_load_json não volta ao frame 0; testes de GPU dependentes do tempo chamam vfx_seek(0) depois do load. (`evidence_count: 3`)
- [`gotchas/restauro-mutante-copy-item-mtime.md`](.ai/gotchas/restauro-mutante-copy-item-mtime.md) — **L0:** Copy-Item mantém a data antiga do backup; o build pula a recompilação. Depois de restaurar `src/`, `touch` antes do teste. (`evidence_count: 1`)

## Sessões (`sessions/`)
- **Sessões anteriores (Fases 0–6H, Lotes B–K, G0–G5, F1–F4, S1, E1, M1, C2, N1, I1, 3a, 3b, AoE-F1, rev5, A1, A2 e MF1 em `.ai/sessions/`):** ver `sessions/README.md` e `concepts/historico-e-decisoes.md`; abra o arquivo da sessão (L2) antes de editar o subsistema.
- [`sessions/2026-11-10-01-fidelidade-aoe-c-d-bb1.md`](.ai/sessions/2026-11-10-01-fidelidade-aoe-c-d-bb1.md) — **L0:** AoE c/d remedidos; BB1 descartado.
- [`sessions/2026-11-10-02-lote-tx1-textura-linear.md`](.ai/sessions/2026-11-10-02-lote-tx1-textura-linear.md) — **L0:** TX1 `6356686`: textura 3D linear; portão 80/80.
- [`sessions/2026-11-10-03-descarte-bb1-compact.md`](.ai/sessions/2026-11-10-03-descarte-bb1-compact.md) — **L0:** Compact: BB1 descartado em `dc2c6d2`.
- [`sessions/2026-11-10-04-lote-1d-media-24-seeds.md`](.ai/sessions/2026-11-10-04-lote-1d-media-24-seeds.md) — **L0:** AoE 1.d `83b75ca`: média de 24 seeds aprovada.
- [`sessions/2026-11-10-05-lote-s3-rastros-sparks.md`](.ai/sessions/2026-11-10-05-lote-s3-rastros-sparks.md) — **L0:** S3 `b4014b9`: rastros Sparks com teste estrutural.
- [`sessions/2026-11-10-06-lote-s4-medicao-projectile.md`](.ai/sessions/2026-11-10-06-lote-s4-medicao-projectile.md) — **L0:** S4 `fc21443`: referência Projectile em 96 seeds.
- [`sessions/2026-11-10-07-compact-s4.md`](.ai/sessions/2026-11-10-07-compact-s4.md) — **L0:** Compact após S4: limite inclusivo de SE corrigido em `8b90f77`; paridade runtime Projectile pendente em 8/12 medidas.
- [`sessions/2026-11-10-08-lote-p1-painel-defasado.md`](.ai/sessions/2026-11-10-08-lote-p1-painel-defasado.md) — **L0:** P1 `267842c`: painel descarta eventos com índice, camada ou shader defasado.
- [`sessions/2026-11-10-09-lote-r1-harness-fila.md`](.ai/sessions/2026-11-10-09-lote-r1-harness-fila.md) — **L0:** R1 `d1fc964`: harness compartilhado extraído e testes de fila reduzidos.
- [`sessions/2026-11-10-10-lote-k2-lows-linear-hdr.md`](.ai/sessions/2026-11-10-10-lote-k2-lows-linear-hdr.md) — **L0:** K2 `e174ff8`: checks LOW redundantes removidos; quatro mutantes seguem mortos.
- [`sessions/2026-11-11-01-compact-k2.md`](.ai/sessions/2026-11-11-01-compact-k2.md) — **L0:** Compact pós-K2: workstream terminal consolidada e próximo candidato Projectile preservado.
- [`sessions/2026-11-11-02-compact-projectile-12-12.md`](.ai/sessions/2026-11-11-02-compact-projectile-12-12.md) — **L0:** Projectile 12/12 consolidado; 96 seeds, desktop 84/84, web 1/1 e regras 0.
- [`sessions/2026-11-11-03-lote-projectile-seed-desempate.md`](.ai/sessions/2026-11-11-03-lote-projectile-seed-desempate.md) — **L0:** Projectile 10/12 `3825587`: desempate de prioridade e seed fixa por camada.
- [`sessions/2026-11-11-04-lote-projectile-12-12-godot.md`](.ai/sessions/2026-11-11-04-lote-projectile-12-12-godot.md) — **L0:** Projectile 12/12 `2ab6621`: paridade total com curvas Bézier e mips Godot.
- [`sessions/2026-11-11-05-lote-costuras-maquinas-estado.md`](.ai/sessions/2026-11-11-05-lote-costuras-maquinas-estado.md) — **L0:** Costuras JS `2ee2ae1`: edicao_viva encapsulada, guarda geração app.js, seleção gradiente e M1-c.
- [`sessions/2026-11-11-06-lote-step-one-interpolacao.md`](.ai/sessions/2026-11-11-06-lote-step-one-interpolacao.md) — **L0:** Física 3D `a6d9fd3`: interpolação suave em accelerate e damp via curve_lerp (step_one).

## Procedimentos (`procedures/`)
- [`procedures/ciclo-lote-tdd-e-oraculo.md`](.ai/procedures/ciclo-lote-tdd-e-oraculo.md) — **L0:** Saída vermelha por mutante/reversão, portão em primeiro plano e oráculo Godot sem cenário com tolerância pré-fixada. (`evidence_count: 4`)

## Conceitos (`concepts/`)
- [`concepts/architecture-overview.md`](.ai/concepts/architecture-overview.md) — **L0:** Camadas de efeito, runtime wasm, painéis, servidor local e fases 0–5 do `PLANO_VFX.md`.
- [`concepts/historico-e-decisoes.md`](.ai/concepts/historico-e-decisoes.md) — **L0:** Commits, portões por marco, histórico das Fases 0–6H e T1–T4 e todas as decisões técnicas (L2 do PROJECT_MEMORY).
