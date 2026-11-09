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
- [`_rules/model-routing.md`](.ai/_rules/model-routing.md) — **L0:** Cada passo do plano leva `rota:`; o manager passa model e effort ao maker e ao checker pela tabela; oráculo um nível acima. (`enforced_by: none`)
- [`_rules/teto-do-bastao-ed185fde.md`](.ai/_rules/teto-do-bastao-ed185fde.md) — **L0:** Prefixo de SessionStart ≤ 10.000 chars; lote fechado vira uma linha no `task.md` e os detalhes ficam só na sessão. (`enforced_by: none`)

## Decisões (`decisions/`)
- [`decisions/0001-stack-architecture.md`](.ai/decisions/0001-stack-architecture.md) [evidence_count: 4] — **L0:** Runtime em C + raylib compilado para WebAssembly, painéis HTML/JS e servidor local Python.
  - *Relations:* `causes: []` | `fixes: []` | `contradicts: []`
  - *Links:* `cites: [_rules/critical-constraint.md]` | `cited_by: []`

## Armadilhas (`gotchas/`)
- [`gotchas/preview-reuses-stale-server.md`](.ai/gotchas/preview-reuses-stale-server.md) — **L0:** preview_start reaproveita servidor antigo; após mudar serve.py, preview_stop + preview_start. (`evidence_count: 1`)
- [`gotchas/bash-heredoc-corrompe-escapes.md`](.ai/gotchas/bash-heredoc-corrompe-escapes.md) — **L0:** Bash tool perde `\n`, `\0` e `\\` em heredoc; editar com Edit/Write. (`evidence_count: 1`)
- [`gotchas/edit-write-cortam-espaco-final.md`](.ai/gotchas/edit-write-cortam-espaco-final.md) — **L0:** Edit/Write aparam espaço no fim da linha; mutante de espaço sobrando usa `printf` com append e confere os bytes. (`evidence_count: 1`)
- [`gotchas/graphify-nao-modela-variaveis.md`](.ai/gotchas/graphify-nao-modela-variaveis.md) — **L0:** graphify acha funções, não variáveis nem campos de estado; costura de estado se confirma lendo o arquivo. (`evidence_count: 2`)
- [`gotchas/load-json-mantem-frame.md`](.ai/gotchas/load-json-mantem-frame.md) — **L0:** vfx_load_json não volta ao frame 0; testes de GPU dependentes do tempo chamam vfx_seek(0) depois do load. (`evidence_count: 3`)
- [`gotchas/restauro-mutante-copy-item-mtime.md`](.ai/gotchas/restauro-mutante-copy-item-mtime.md) — **L0:** Copy-Item mantém a data antiga do backup; o build pula a recompilação. Depois de restaurar `src/`, `touch` antes do teste. (`evidence_count: 1`)

## Sessões (`sessions/`)
- [`sessions/2026-11-03-03-fase-6-demo-godot.md`](.ai/sessions/2026-11-03-03-fase-6-demo-godot.md) — **L0:** Fase 6 (6A a 6F) entregue; 6F corrigida após REJECT; falta a 6G.

- [`sessions/2026-11-03-04-fase-6g-prefabs.md`](.ai/sessions/2026-11-03-04-fase-6g-prefabs.md) — **L0:** Fase 6G (prefabs compostos) commit 4dc6449; checker APPROVE na rodada 1.

- [`sessions/2026-11-04-01-fase-6h-cor.md`](.ai/sessions/2026-11-04-01-fase-6h-cor.md) — **L0:** Fase 6H (H1 linear, H2 glow, H3 dupla conversão) medida contra Godot 4.7.2 sem cenário; AoE01 q70/q90 iguais.

- [`sessions/2026-11-04-02-rtk-e-plano-testes.md`](.ai/sessions/2026-11-04-02-rtk-e-plano-testes.md) — **L0:** RTK enxuto (hook global) e plano de testes T1–T4 aguardando aprovação.

- [`sessions/2026-11-04-03-testes-e-roteamento.md`](.ai/sessions/2026-11-04-03-testes-e-roteamento.md) — **L0:** T1–T4 (`2243fb5`), check_rules corrigido (`81730d0`), split de testes (`39bcb42`), roteamento por rota (`0164ac0`); portão 60/60.

- [`sessions/2026-11-07-01-lows-lote-a.md`](.ai/sessions/2026-11-07-01-lows-lote-a.md) — **L0:** Auditoria de `b71423a` fechada (`eadd3d4`, `df6d9ed`, `7319f66`), Passo 0 dos LOWs de C Lote A (contrato `u_hdr`, `fa37d68`) Lote B (`tem_camadas` com `vfx_parse`, `af5e3bc`) Lote C (consertos na paridade e corte do `reload`, `c703c5f`) Lote D (espelho do shell, `build/web` limpo, `git_check` sem autocrlf, `f827abe`) e Lote E (`geracao` em `app.js`, `ad0fb3e`); portão 64/64 e 1/1.

- [`sessions/2026-11-07-02-faiscas-3d.md`](.ai/sessions/2026-11-07-02-faiscas-3d.md) — **L0:** Lote A (faíscas 3D) em 437df5a: oráculo revisão 4 com 24 seeds espaçadas (q25 0,934, q33 1,100), mipmap trilinear em TEX_PLAIN, baselines 6h regravadas à mão; checker APPROVE.

- [`sessions/2026-11-07-03-lote-b-abrir.md`](.ai/sessions/2026-11-07-03-lote-b-abrir.md) — **L0:** Lote B (`abrir()` em voo) em bafc0b2: `irPara` sincroniza o seletor e devolve `ARQUIVO`/`salvo` via `emAbertura`; checker-critical BLOCK por prova, APPROVE na rodada 2.

- [`sessions/2026-11-07-04-costuras-lote-b.md`](.ai/sessions/2026-11-07-04-costuras-lote-b.md) — **L0:** Mapa de 13 máquinas implícitas verificado (bugs: M1, M2, M4, M9); Lote B/M1 em c9516d1, checker APPROVE na rodada 1.

- [`sessions/2026-11-07-05-costuras-lote-c.md`](.ai/sessions/2026-11-07-05-costuras-lote-c.md) — **L0:** Lote C (M4) em 5c735ce: `pointercancel` restaura o estado de antes do `pointerdown` na curva e no gradiente (inclui `ed.sel`); checker APPROVE na rodada 1.

- [`sessions/2026-11-07-06-lote-g-painel-defasado.md`](.ai/sessions/2026-11-07-06-lote-g-painel-defasado.md) — **L0:** Lote G em e466dda: `efeitoDoPainel`; viva fecha contra o efeito do painel; painel defasado ignora edições; checker APPROVE na rodada 2.

- [`sessions/2026-11-07-07-lote-h-restauro-painel.md`](.ai/sessions/2026-11-07-07-lote-h-restauro-painel.md) — **L0:** Lote H em 3b3db03: restauro que falha remonta o painel (`remontarPainel`); checker APPROVE na rodada 1; portão medido 68/68 e 1/1.

- [`sessions/2026-11-07-08-lote-i-hlow.md`](.ai/sessions/2026-11-07-08-lote-i-hlow.md) — **L0:** Lote I em 5f62f8c: C5/C6 garantem uma remontagem no restauro que dá certo; checker APPROVE na rodada 2; portão medido 68/68 e 1/1.

- [`sessions/2026-11-07-09-reflect-e-teto.md`](.ai/sessions/2026-11-07-09-reflect-e-teto.md) — **L0:** `/reflect` em `c7663bb`; teto do bastão aplicado ao `task.md`; arquivo dos Lotes D e F e da tabela M1–M13.

- [`sessions/2026-11-07-10-lote-g0-shaders.md`](.ai/sessions/2026-11-07-10-lote-g0-shaders.md) — **L0:** Lote G0 em f461840: `geracaoShaders` → `web/carga_shaders.js`; C1 MS T1–T5; checker APPROVE na rodada 1; portão 69/69 e 1/1.

- [`sessions/2026-11-07-11-lote-g0b-edicao-viva.md`](.ai/sessions/2026-11-07-11-lote-g0b-edicao-viva.md) — **L0:** Lote G0b em 8120cb2: MV (`pendente`, `fechamento`, `antesDaEdicaoViva`, `fecharEdicaoViva`) → `web/edicao_viva.js`; C1 de caracterização verde no HEAD; checker APPROVE na rodada 1; portão 70/70 e 1/1.

- [`sessions/2026-11-04-04-exports-e-glob.md`](.ai/sessions/2026-11-04-04-exports-e-glob.md) — **L0:** Teste de exports wasm nos dois sentidos e registro por glob (`6dc013c`); portão 63/63 após `414424e`.

- [`sessions/2026-11-07-12-lotes-g0c-g0d-j.md`](.ai/sessions/2026-11-07-12-lotes-g0c-g0d-j.md) — **L0:** Lotes G0c (MH, `ef22da0`), G0d (MF, `f07fbe4`) e J (A1/A2 da fila, `01b19c4`); checker APPROVE em todos; próximo G0e (MA).

- [`sessions/2026-11-08-02-lote-g0e-abertura.md`](.ai/sessions/2026-11-08-02-lote-g0e-abertura.md) — **L0:** Lote G0e (MA abertura) em `05799d2`: `abrir` → `web/abertura.js`, só movimento; C1 verde antes e depois; checker APPROVE rodada 1.

- [`sessions/2026-11-08-01-lote-k-teto-tint.md`](.ai/sessions/2026-11-08-01-lote-k-teto-tint.md) — **L0:** AoE × Godot em 100 quadros e Lote K em `db020f9` (teto do tint 1024 → 65504); checker-critical APPROVE; `strip` instável pendente.

- [`sessions/2026-11-08-03-lote-s1-strip.md`](.ai/sessions/2026-11-08-03-lote-s1-strip.md) — **L0:** Lote S1 em `f13c66f`: `test_strip` imprime relatório na divergência; ~410 rodadas sem reprodução; causa aberta, S2 espera evidência.

- [`sessions/2026-11-08-04-lote-g1-novo.md`](.ai/sessions/2026-11-08-04-lote-g1-novo.md) — **L0:** Lote G1 (`novo()` restaura quando o runtime recusa) em `84bf0d6`; test_novo_restaura 4 casos; checker APPROVE rodada 1; G2 pendente.

- [`sessions/2026-11-08-05-lote-g2-sse-shader.md`](.ai/sessions/2026-11-08-05-lote-g2-sse-shader.md) — **L0:** Lote G2 em `e88543d`: `aoMudarEmDisco` remonta o painel e mostra o erro de um 404 de shader; teste `G2:` em `test_low_c.js`; checker APPROVE rodada 1; G3 pendente.

- [`sessions/2026-11-08-06-lote-g3-selecionada.md`](.ai/sessions/2026-11-08-06-lote-g3-selecionada.md) — **L0:** Lote G3 em 6a7ca17: deslocar/remover mudam selecionada junto com a edição; mudarAgora restaura a seleção de antes; checker-critical APPROVE rodada 1; portão 74/74 e 1/1.

- [`sessions/2026-11-08-07-lote-g4-g5-fila-abertura.md`](.ai/sessions/2026-11-08-07-lote-g4-g5-fila-abertura.md) — **L0:** Lote G4+G5 em efac1e5: `documento` descarta edição na fila após abrir; abrir(c) sobre abrir(b) volta ao a; checker-critical APPROVE rodada 1; 92/92 JS e portão medido antes do ajuste de teste.

- [`sessions/2026-11-08-08-lote-f1-f4-abrir-superado.md`](.ai/sessions/2026-11-08-08-lote-f1-f4-abrir-superado.md) — **L0:** Lote F1+F3+F4 em 83ffe7a e F1b-F1d em 7042396: abrir superado, novo/importar com edição enfileirada, irPara em voo; checker-critical APPROVE rodada 3 (BLOCK nas rodadas 1 e 2).

- [`sessions/2026-11-09-01-lotes-e1-n1-m1-c2.md`](.ai/sessions/2026-11-09-01-lotes-e1-n1-m1-c2.md) — **L0:** E1 CRLF (`eaf0ff7`), M1 testes importarGodot (`7dded1f`) e C2 gestos de canvas (`e098926`); portão 132/132 JS; próximo N1 `salvar()`.

## Procedimentos (`procedures/`)
- [`procedures/ciclo-lote-tdd-e-oraculo.md`](.ai/procedures/ciclo-lote-tdd-e-oraculo.md) — **L0:** Saída vermelha por mutante/reversão, portão em primeiro plano e oráculo Godot sem cenário com tolerância pré-fixada. (`evidence_count: 4`)

## Conceitos (`concepts/`)
- [`concepts/architecture-overview.md`](.ai/concepts/architecture-overview.md) — **L0:** Camadas de efeito, runtime wasm, painéis, servidor local e fases 0–5 do `PLANO_VFX.md`.
- [`concepts/historico-e-decisoes.md`](.ai/concepts/historico-e-decisoes.md) — **L0:** Commits, portões por marco, histórico das Fases 0–6H e T1–T4 e todas as decisões técnicas (L2 do PROJECT_MEMORY).
