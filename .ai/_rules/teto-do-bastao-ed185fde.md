---
type: Rule
title: Teto do Bastão e Higiene do task.md
pinned: true
tier: semantic
applies_to: ["*"]
paths: ["task.md", "CLAUDE.md", "AGENTS.md", "PROJECT_MEMORY.md", ".ai/index.md"]
enforced_by: none
abstract: "Prefixo inline de SessionStart <= 10.000 chars; lote fechado vira uma linha no task.md e os detalhes ficam só na sessão."
summary: "Medido em 2026-11-07: 38.099 chars, task.md com 22.156 (58%). Causa: cada lote fechado ficava no task.md e na página da sessão. O /compact colapsa lotes fechados, limita o verbatim_residue aos 2 lotes mais recentes e pergunta antes de cortar."
evidence_count: 5
supporting_sessions: [2026-11-07-04, 2026-11-07-05, 2026-11-07-06, 2026-11-07-07, 2026-11-07-08]
generated:
  by: agent:claude-opus-5-5
  at: 2026-11-07T00:00:00Z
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
O prefixo inline de SessionStart (`CLAUDE.md` + `AGENTS.md` + `.ai/index.md` + `PROJECT_MEMORY.md` + `task.md`) fica em no máximo 10.000 chars. [measured] 2026-11-07: 38.099; o `task.md` respondia por 22.156 (58%) e é o único que cresce a cada lote.
</teto>

## Como aplicar (no `/compact`, antes de gravar o bastão)
1. Lote fechado vira uma linha: `[x] Lote X — <o que mudou> — <commit> — detalhes em .ai/sessions/<arquivo>.md`.
2. A spec, os números do checker e o `RED` literal de lote fechado ficam só na página da sessão.
3. `<verbatim_residue>` guarda só os commits e comandos dos 2 lotes mais recentes.
4. Se a soma passar de 10.000, pare e diga ao usuário qual seção cortar; nunca corte o `task.md` em silêncio.
