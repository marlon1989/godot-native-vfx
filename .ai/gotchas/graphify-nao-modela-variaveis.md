---
type: Gotcha
title: "graphify não modela variáveis nem campos de estado"
tier: semantic
abstract: "graphify acha funções, mas não variáveis nem campos de estado; costura de máquina de estado se confirma lendo o arquivo."
summary: "Em 2026-11-07-04 e -08, path/explain sobre campos (paused, efeitoDoPainel) não acharam nó e a DFS desviou para tests/test_screen.c. Toda costura foi confirmada lendo web/app.js e web/painel.js."
applies_to: [javascript, c]
paths: ["web/**/*", "src/**/*", "graphify-out/**/*"]
enforced_by: none
evidence_count: 2
supporting_sessions: [2026-11-07-04, 2026-11-07-08]
valid_from: 2026-11-07T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites: []
cited_by: []
---

# graphify não modela variáveis nem campos de estado

**Sintoma:** `graphify update .` indexa 2.206 nós e acha funções por nome, mas `path`/`explain` sobre campos de estado falham (`No node matching 'paused' found.`); `efeitoDoPainel` não existe como nó e a DFS desvia para arquivos de teste (`tests/test_screen.c`).

**Causa:** o grafo tem funções e arquivos como nós, não variáveis de módulo.

**Como aplicar:** use o graphify para localizar a função; para costura de máquina de estado (quem lê e quem grava um campo), abra o arquivo e leia, e registre no `task.md` que a verificação foi por leitura.
