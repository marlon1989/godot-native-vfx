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
- **Sessões anteriores (Fases 0–6H até Lote G0e, em `.ai/sessions/`):** ver `sessions/README.md` e `concepts/historico-e-decisoes.md`; abra o arquivo da sessão (L2) antes de editar o subsistema. Inclui 2026-11-02-01, 2026-11-02-02, 2026-11-03-01, 2026-11-03-02, que não tinham ponteiro.


- [`sessions/2026-11-08-03-lote-s1-strip.md`](.ai/sessions/2026-11-08-03-lote-s1-strip.md) — **L0:** Lote S1 em `f13c66f`: `test_strip` imprime relatório na divergência; ~410 rodadas sem reprodução; causa aberta, S2 espera evidência.

- [`sessions/2026-11-08-04-lote-g1-novo.md`](.ai/sessions/2026-11-08-04-lote-g1-novo.md) — **L0:** Lote G1 (`novo()` restaura quando o runtime recusa) em `84bf0d6`; test_novo_restaura 4 casos; checker APPROVE rodada 1; G2 pendente.

- [`sessions/2026-11-08-05-lote-g2-sse-shader.md`](.ai/sessions/2026-11-08-05-lote-g2-sse-shader.md) — **L0:** Lote G2 em `e88543d`: `aoMudarEmDisco` remonta o painel e mostra o erro de um 404 de shader; teste `G2:` em `test_low_c.js`; checker APPROVE rodada 1; G3 pendente.

- [`sessions/2026-11-08-06-lote-g3-selecionada.md`](.ai/sessions/2026-11-08-06-lote-g3-selecionada.md) — **L0:** Lote G3 em 6a7ca17: deslocar/remover mudam selecionada junto com a edição; mudarAgora restaura a seleção de antes; checker-critical APPROVE rodada 1; portão 74/74 e 1/1.

- [`sessions/2026-11-08-07-lote-g4-g5-fila-abertura.md`](.ai/sessions/2026-11-08-07-lote-g4-g5-fila-abertura.md) — **L0:** Lote G4+G5 em efac1e5: `documento` descarta edição na fila após abrir; abrir(c) sobre abrir(b) volta ao a; checker-critical APPROVE rodada 1; 92/92 JS e portão medido antes do ajuste de teste.

- [`sessions/2026-11-08-08-lote-f1-f4-abrir-superado.md`](.ai/sessions/2026-11-08-08-lote-f1-f4-abrir-superado.md) — **L0:** Lote F1+F3+F4 em 83ffe7a e F1b-F1d em 7042396: abrir superado, novo/importar com edição enfileirada, irPara em voo; checker-critical APPROVE rodada 3 (BLOCK nas rodadas 1 e 2).

- [`sessions/2026-11-09-04-lote-a2-curvas-interpoladas.md`](.ai/sessions/2026-11-09-04-lote-a2-curvas-interpoladas.md) — **L0:** Lote A2 em `4fee098`: curvas e rampa 3D interpoladas com meio texel; GroundMarkBright ímpares 31–39 de 0,05 a 0,40 (q37 fora de 0,3); superada pela sessão 05 (portão fechado).

- [`sessions/2026-11-09-05-lote-a2-fechado.md`](.ai/sessions/2026-11-09-05-lote-a2-fechado.md) — **L0:** A2 fechado em `8bd9dae`: baseline regravada com aprovação; checker APPROVE rodada 2; q37 0,40 dispensado pelo usuário; portão 78/78 e 1/1.

- [`sessions/2026-11-09-03-lote-a1-quadro-do-start.md`](.ai/sessions/2026-11-09-03-lote-a1-quadro-do-start.md) — **L0:** Lote A1 em `2ede389`: camada com start > 0 não desenha no quadro do start (Godot); AoE01 q30 MAD 2,74 → 1,41; `365e158` ajusta test_tempo3d para o q61; checker-critical APPROVE rodada 2; A2 em `4fee098`, portão vermelho.
- [`sessions/2026-11-09-06-lote-3a-clamp-gradiente.md`](.ai/sessions/2026-11-09-06-lote-3a-clamp-gradiente.md) — **L0:** Lote 3a em `1a93d6c`: gradiente 2D com clamp; topo do Cylinder a 0-3 px do Godot; arquivada do commit, não re-medida.
- [`sessions/2026-11-09-07-lote-3b-u-time-efeito.md`](.ai/sessions/2026-11-09-07-lote-3b-u-time-efeito.md) — **L0:** Lote 3b em `827dc3a`: `u_time` 3D é o quadro do efeito; ShockwaveRings 38,5% -> 9,0%; arquivada do commit.
- [`sessions/2026-11-09-08-lote-i1-instance-tscn.md`](.ai/sessions/2026-11-09-08-lote-i1-instance-tscn.md) — **L0:** Lote I1 em `7c0076f`: importador segue `instance=` de `.tscn`; AoE01 e AoE02 (24 camadas); arquivada do commit.
- [`sessions/2026-11-09-09-lote-aoe-f1-nascimento-3d.md`](.ai/sessions/2026-11-09-09-lote-aoe-f1-nascimento-3d.md) — **L0:** Lote AoE-F1 em `1e4603b`: nascimento das particles3d (fractional_delta, regra F1b); arquivada do commit.
- [`sessions/2026-11-09-10-oraculo-faiscas-revisao-5.md`](.ai/sessions/2026-11-09-10-oraculo-faiscas-revisao-5.md) — **L0:** Oráculo das faíscas revisão 5 em `5c6d170`: 48 seeds, cauda q38; cilindro no quadro 0 sem mudança; arquivada do commit.
- [`sessions/2026-11-09-11-lote-mf1-medicao-harness.md`](.ai/sessions/2026-11-09-11-lote-mf1-medicao-harness.md) — **L0:** Lote MF1 em `4fe5a3e`: harness comparar_aoe.py; b fechado (0,997/1,010/0,992); c e d abertos (ImpactFlare q40 0,834, ImpactParticles q40 0,825, cor AoE01 q45 FALHA); checker BLOCK rodadas 1-3.
- [`sessions/2026-11-10-01-fidelidade-aoe-c-d-bb1.md`](.ai/sessions/2026-11-10-01-fidelidade-aoe-c-d-bb1.md) — **L0:** c/d do AoE remedidos (captura antiga do Godot cinza); ImpactFlare achatado por draw_facing, BB1 descartado (muda Projectile); commit `739026b`.
- [`sessions/2026-11-10-02-lote-tx1-textura-linear.md`](.ai/sessions/2026-11-10-02-lote-tx1-textura-linear.md) — **L0:** Lote TX1 em `6356686`: textura de partícula 3D filtrada em linear; ImpactParticles q40 0,825->1,001; ImpactFlare q40 0,834->0,865; checker APPROVE rodada 3; BB1 descartado em `dc2c6d2`.
- [`sessions/2026-11-10-03-descarte-bb1-compact.md`](.ai/sessions/2026-11-10-03-descarte-bb1-compact.md) — **L0:** Compact após `dc2c6d2`: BB1 descartado pelo usuário; nenhum código do BB1 no repo; terminal_state completed.

- [`sessions/2026-11-09-02-reflect-e-compact.md`](.ai/sessions/2026-11-09-02-reflect-e-compact.md) — **L0:** `/reflect` (Achado 0 poda e Propostas 1-6) e `/compact` em 2026-11-09; nada commitado; prefixo 22.799 chars, teto 10.000 estourado.
- [`sessions/2026-11-09-01-lotes-e1-n1-m1-c2.md`](.ai/sessions/2026-11-09-01-lotes-e1-n1-m1-c2.md) — **L0:** E1 CRLF (`eaf0ff7`), M1 testes importarGodot (`7dded1f`) e C2 gestos de canvas (`e098926`); portão 132/132 JS; próximo N1 `salvar()`.

## Procedimentos (`procedures/`)
- [`procedures/ciclo-lote-tdd-e-oraculo.md`](.ai/procedures/ciclo-lote-tdd-e-oraculo.md) — **L0:** Saída vermelha por mutante/reversão, portão em primeiro plano e oráculo Godot sem cenário com tolerância pré-fixada. (`evidence_count: 4`)

## Conceitos (`concepts/`)
- [`concepts/architecture-overview.md`](.ai/concepts/architecture-overview.md) — **L0:** Camadas de efeito, runtime wasm, painéis, servidor local e fases 0–5 do `PLANO_VFX.md`.
- [`concepts/historico-e-decisoes.md`](.ai/concepts/historico-e-decisoes.md) — **L0:** Commits, portões por marco, histórico das Fases 0–6H e T1–T4 e todas as decisões técnicas (L2 do PROJECT_MEMORY).
