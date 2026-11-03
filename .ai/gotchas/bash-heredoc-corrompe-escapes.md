---
type: Gotcha
title: "Bash tool corrompe escapes em heredoc"
pinned: false
tier: semantic
abstract: "Na Bash tool deste ambiente, heredocs perdem `\n`, `\0` e `\\`; usar Edit/Write para editar código."
summary: "Observado na Fase 3: ao gravar C por heredoc na Bash tool, sequências de escape viraram texto errado, quebrando um NUL em vfx.c e um `failed` não zerado. Corrigido à mão. Para editar arquivos, usar Edit ou Write, que não passam pelo shell."
applies_to: [c, javascript, python]
paths: ["src/**/*", "web/**/*", "server/**/*", "tests/**/*"]
enforced_by: none
evidence_count: 1
valid_from: 2026-11-03T04:30:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites: []
cited_by: []
---

# Bash tool corrompe escapes em heredoc

<gotcha>
Heredocs passados pela Bash tool deste ambiente não preservam `\n`, `\0` e `\\`. Editar código C ou JS com heredoc pode gravar um arquivo que compila mas está errado.
</gotcha>

**Como aplicar:** editar arquivos com as ferramentas Edit ou Write. Se for preciso usar shell, conferir o arquivo gravado com `grep` antes de confiar nele.
