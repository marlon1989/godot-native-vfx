---
workstream_id: v020-hdr-linear
active_lote: null
terminal_state: completed
from_agent: compact (GPT-6.2 Sol high)
to_agent: coordinator
updated_at: 2026-11-17
claim_policy: offer_not_claim
last_commit: 1dcecde
---

# Bastão da Sessão (`task.md` — Breakpoint 4)

<handoff_baton workstream="v020-hdr-linear" active_lote="null" terminal_state="completed" target_agent="coordinator">
Lotes 1–3 da v0.2.0-dev e calibração AA concluídos. HEAD `1dcecde`. Evidências em `.ai/sessions/2026-11-17-03-compact-lote3-e-calibracao-62.md`.
</handoff_baton>

## Lotes fechados

- [x] Lote 1 — C-H1-03: medir e cobrir BLEND_ALPHA sobre +Inf — `05800ee` — detalhes em `.ai/sessions/2026-11-17-02-compact-v020-hdr-c-h1-03-r-h1-04.md`.
- [x] Lote 2 — R-H1-04: color_ramp de trail3d linear convertido em float highp — `2a5d1fb` — detalhes em `.ai/sessions/2026-11-17-02-compact-v020-hdr-c-h1-03-r-h1-04.md`.
- [x] Lote 3 — R-H3-02: `use_red_as_alpha` linear em RGBA16F e `u_red_alpha` — `ad34a6d` — detalhes em `.ai/sessions/2026-11-17-03-compact-lote3-e-calibracao-62.md`.
- [x] Calibração AA 2026-11-17 — esteira GPT-6.2 Sol/Astra e Argon condicional — `67e6dc9` e `1dcecde` — detalhes em `.ai/sessions/2026-11-17-03-compact-lote3-e-calibracao-62.md`.

Histórico em `.ai/sessions/README.md`.

## Candidatos abertos

Ofertas ao coordenador, sem reivindicar execução nem abrir lote:

- Low opcional de `test_internal_slots` em `tests/test_draw_trail3d.c`.
- DICAS em `web/painel.js`.

## Access & Verification

[measured, fornecido] Portão histórico `task-290` em `ad34a6d`: desktop `94/94 PASS` (`250.25s`), web `2/2 PASS` (`3.09s`). Calibração `task-367`: dry-runs OK e paridade JSON de 64 modelos.

<verbatim_residue>
- `ad34a6d`
- `1dcecde`
- `cmake --workflow --preset desktop && cmake --workflow --preset web` (portão histórico)
</verbatim_residue>
