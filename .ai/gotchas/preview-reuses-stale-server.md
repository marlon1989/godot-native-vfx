---
type: Gotcha
title: "preview_start reaproveita servidor antigo"
tier: semantic
abstract: "preview_start reaproveita o servidor vfx-web já rodando; mudança no server/serve.py só vale após preview_stop + preview_start."
summary: "Observado na Fase 1: o servidor antigo continuava no ar e servia sem o endpoint /events até reiniciar o preview."
evidence_count: 1
generated:
  by: agent
  at: 2026-11-02T23:43:29Z
valid_from: 2026-11-02T23:43:29Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites: []
cited_by: []
---

# preview_start reaproveita servidor antigo

<gotcha>
Ao alterar `server/serve.py`, um `preview_start` com o servidor `vfx-web` já rodando reaproveita o processo antigo e a página não ganha as rotas novas (ex.: `/events`).
Correção: `preview_stop` com o `serverId` atual e depois `preview_start` de novo.
</gotcha>
