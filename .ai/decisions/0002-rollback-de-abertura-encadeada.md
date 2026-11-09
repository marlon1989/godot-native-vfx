---
type: Decision
title: "Rollback de abertura encadeada volta ao estado anterior à cadeia"
tier: semantic
applies_to: ["web/**/*.js"]
paths: ["web/abertura.js", "web/fila.js"]
enforced_by: none
abstract: "abrir(c) que falha sobre um abrir(b) ou irPara em voo restaura o estado de antes do abrir(b) (o efeito a), nunca b.json com conteúdo parcial."
summary: "Decisão do usuário em 2026-11-08, reafirmada em 2026-11-09. abrir usa emAbertura como anterior quando há abertura superada em voo, e a falha reaplica via restaurarAbertura, como o irPara. Consequência aceita: a cadeia de três aberturas não para em b."
evidence_count: 3
supporting_sessions: [2026-11-08-07, 2026-11-08-08, 2026-11-09-01]
valid_from: 2026-11-08T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
  similarity_candidate: [sessions/2026-11-08-07-lote-g4-g5-fila-abertura.md]
cites: [gotchas/escrita-apos-await-sem-guarda-de-geracao.md]
cited_by: []
---

# Rollback de abertura encadeada volta ao estado anterior à cadeia

## Decisão
Quando `abrir(c)` falha e havia um `abrir(b)` ou um `irPara` em voo, o estado visível (`ARQUIVO`, `salvo`, seletor, efeito) volta ao de antes do `abrir(b)`, o efeito `a`. Nunca fica em `b.json` com o conteúdo do `irPara`.

## Mecanismo
- `abrir` usa `emAbertura` como `anterior` quando existe abertura superada em voo.
- A falha reaplica o anterior por `restaurarAbertura`, no mesmo padrão do `irPara`.
- `irPara` zera `emAbertura` ao terminar se for o mais novo (`minha === geracao`).

## Consequência aceita
A cadeia de três aberturas não para em `b`; o usuário aprovou isso em 2026-11-09 ("cadeia de aberturas volta ao `a`").
