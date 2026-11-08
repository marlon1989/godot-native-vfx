---
title: Restaurar arquivo com Copy-Item mantém a data antiga
evidence_count: 1
valid_from: 2026-11-08T00:00:00Z
valid_to: null
cites: [.ai/sessions/2026-11-08-03-lote-s1-strip.md]
---

# Restaurar arquivo com Copy-Item mantém a data antiga

Quando um backup é restaurado com `Copy-Item`, a data de modificação do backup volta junto. O `make`/ninja então pode não recompilar e linkar o objeto do mutante, e o teste "sem mutante" falha por causa do build, não do código.

**Why:** Lote S1 teve 5 rodadas "sem mutante" falhando antes de `touch` em `src/vfx.c`.

**How to apply:** depois de restaurar um arquivo de `src/` a partir de backup, rode `touch` nele (ou confira o hash do objeto) antes de testar sem mutante. Confira também com `git diff --stat -- src/`.
