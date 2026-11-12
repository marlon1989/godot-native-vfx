---
type: Procedure
title: "Ciclo de Lote TDD, Mutante Cirúrgico e Oráculo Godot"
tier: procedural
applies_to: ["*"]
paths: ["tests/**/*", "src/**/*", "web/**/*"]
enforced_by: none
abstract: "Sequência padrão por lote: saída vermelha provada por mutante ou reversão, portão em primeiro plano e aferição de oráculo Godot sem cenário."
summary: "Workflow extraído das sessões 6H, T1-T4, exports e Lotes A-E. Garante evidência vermelha real sem corrupção de bytes por heredoc/Edit, execução síncrona do portão CMake e revisão pelo checker dentro do teto de 3 rodadas."
evidence_count: 15
supporting_sessions: [2026-11-04-01, 2026-11-04-03, 2026-11-04-04, 2026-11-07-01, 2026-11-08-05, 2026-11-08-06, 2026-11-08-07, 2026-11-08-08, 2026-11-09-01, 2026-11-11-08, 2026-11-12-03, 2026-11-12-04, 2026-11-12-06, 2026-11-12-07, 2026-11-12-08]
valid_from: 2026-11-07T00:00:00Z
valid_to: null
cites:
  - _rules/test-policy.md
  - _rules/model-routing.md
  - gotchas/bash-heredoc-corrompe-escapes.md
  - gotchas/edit-write-cortam-espaco-final.md
  - gotchas/load-json-mantem-frame.md
cited_by: [gotchas/escrita-apos-await-sem-guarda-de-geracao.md]
---

# Ciclo de Lote TDD, Mutante Cirúrgico e Oráculo Godot

## Passos de Execução por Lote

1. **Fixar Contrato e Tolerância:** Antes de medir ou codificar, declare a `rota:` conforme `.ai/_rules/model-routing.md` e, em testes visuais/numéricos contra o Godot 4.7.2, fixe a tolerância (ex.: ±6 por canal, ±2 px) antes de colher a medição, sempre em render sem cenário. Em oráculo estatístico, o teto de erro padrão (SE $\le 5\%$) também é fixado antes; se a medição passar do teto, aumente as seeds (24 em 2026-11-10-04, 96 para 144 em 2026-11-11-08) e nunca afrouxe o teto nem a faixa.
2. **Provar a Saída Vermelha:** Escreva o teste ou aplique um mutante cirúrgico na linha protegida e capture a falha literal (`FAIL` ou `AssertionError` com `exit != 0`). Em testes de GPU que dependem do quadro, chame `vfx_seek(0)` após `vfx_load_json`. Não use heredoc do Bash e, se o mutante depender de espaço no fim da linha, use `printf ... >>` e confira com `od -c`.
3. **Implementar e Limpar Mutantes:** Aplique a correção mínima respeitando os limites de `tools/check_rules.py` (funções ≤ 30L, arquivos ≤ 500L, ≤ 4 parâmetros) e reverta qualquer mutante ou fixture temporária confirmando com `git diff --quiet` nos alvos de teste.
4. **Rodar o Portão em Primeiro Plano (`rtk err`):** Execute `rtk err cmake --workflow --preset desktop && rtk err cmake --workflow --preset web` e `python tools/check_rules.py` de forma síncrona e colha a evidência literal (saída vermelha do mutante isolado + verde final). Em lotes $\le 2$ arquivos com spec fechada, execute inline sem spawnar `@maker`.
5. **Submeter ao `@checker` Estático (1 Turno, Teto de 1 Reauditoria):** Despache para o `@checker` no modelo/esforço da rota passando o `git diff` e a saída literal já medida. O `@checker` audita estaticamente em 1 turno Read-Only (sem recompilar C nem rodar loop de mutantes no terminal). Se der `BLOCK` apenas por teste/doc ou 1 mutante pontual, corrija inline, prove a morte do mutante no terminal e feche sem reabrir o `@checker`.
6. **Fechar o Lote:** Depois do `APPROVE` e de qualquer ajuste pedido pelo checker, rode o portão inteiro na árvore final e só então faça o commit. O `[measured]` da página da sessão é o da árvore commitada; se o portão foi medido antes do último ajuste, diga isso explicitamente.
