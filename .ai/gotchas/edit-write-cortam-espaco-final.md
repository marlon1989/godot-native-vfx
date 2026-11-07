---
type: Gotcha
title: "Edit e Write cortam o espaço do fim da linha"
abstract: "As ferramentas Edit e Write aparam espaço no fim da linha; para plantar espaço sobrando num mutante, use printf com append e confira os bytes."
evidence_count: 1
valid_from: 2026-11-07T00:00:00Z
cites:
  - gotchas/bash-heredoc-corrompe-escapes.md
cited_by: []
---

# Edit e Write cortam o espaço do fim da linha

**Sintoma:** no Lote D (2026-11-07), o maker plantou `int x; ` (com espaço no fim) em `tests/harness.h` com Edit/Write para provar que `tests/test_git_check.py` pega espaço sobrando. O teste deu OK: falso verde, porque o espaço nunca foi gravado.

**Causa:** as ferramentas Edit e Write aparam o espaço do fim da linha no conteúdo gravado.

**Como aplicar:** num mutante que depende de espaço no fim da linha, use `printf 'int x; \n' >> arquivo` (sem heredoc, sem escapes; ver `.ai/gotchas/bash-heredoc-corrompe-escapes.md`), confira os bytes com `od -c` antes de rodar o teste e restaure por cópia de backup, confirmando com `git diff --quiet`.
