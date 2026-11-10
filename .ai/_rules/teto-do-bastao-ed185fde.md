---
type: Rule
title: Teto do Bastão e Higiene do task.md
pinned: true
tier: semantic
applies_to: ["*"]
paths: ["task.md", "CLAUDE.md", "AGENTS.md", "PROJECT_MEMORY.md", ".ai/index.md"]
enforced_by: none
abstract: "Bastão dinâmico (PROJECT_MEMORY.md + task.md) <= 8.000 chars e prefixo total <= 18.500 chars (~4,5k tokens); lote fechado vira 1 linha."
summary: "Medido em 2026-11-10 após poda Anti-Burn: task.md caiu de 14.190 para 4.624 chars e o prefixo total para 18.265 chars (~4,5k tokens)."
evidence_count: 6
supporting_sessions: [2026-11-07-04, 2026-11-07-05, 2026-11-07-06, 2026-11-07-07, 2026-11-07-08, 2026-11-09-02]
generated:
  by: agent:claude-fable-5-2
  at: 2026-11-10T00:00:00Z
valid_from: 2026-11-07T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites: []
cited_by: []
---

# Teto do Bastão e Higiene do `task.md`

<teto>
O bastão mutável (`PROJECT_MEMORY.md` + `task.md`) fica em no máximo **8.000 chars** (`task.md` $\le 5.000$ chars), e a soma total do prefixo inline (`CLAUDE.md` + `AGENTS.md` + `.ai/index.md` + `PROJECT_MEMORY.md` + `task.md`) em no máximo **18.500 chars** (~4.500 tokens). [measured] 2026-11-10: bastão mutável em 7.957 chars (`PROJECT_MEMORY.md` 3.333 + `task.md` 4.624) e prefixo total em 18.265 chars (`CLAUDE.md` 4.206 + `AGENTS.md` 501 + `.ai/index.md` 5.601 + bastão 7.957).
</teto>

## Como aplicar (no `/compact`, antes de gravar o bastão)
1. Lote fechado vira uma linha: `[x] Lote X — <o que mudou> — <commit> — detalhes em .ai/sessions/<arquivo>.md`.
2. A spec, os números do checker e o `RED` literal de lote fechado ficam só na página da sessão.
3. `<verbatim_residue>` guarda só os commits e comandos dos 2 lotes mais recentes.
4. Se a soma passar de 10.000, pare e diga ao usuário qual seção cortar; nunca corte o `task.md` em silêncio.
