# `.ai/sessions/` — Arquivo Histórico de Sessões (Episodic Tier)

> **REGRA DE OURO:** NUNCA carregue `.ai/sessions/` na íntegra em uma sessão normal.
> Esta pasta só é lida pelo comando `/reflect` (executado pelo **Claude Opus 5.5**) ou sob demanda via `reload context` / retomada de `newer_unended_session` (`#1512`, `#1803`).
> Sessões > 30 dias passam por **Tier-Down Extrativo A2**: preservam `abstract:` (L0 ≤ 256B), `summary:` (L1 ≤ 500B) e `keep_tokens` / `<verbatim_residue>`, e podam a narrativa longa (`compacted: true` é terminal e imune a evicção acidental — `#1632`).

## Sessões recentes

- Auditoria 24 seeds (`VFX_Sparks`, `AoE01`), triagem `Impact`/`Muzzle` e 2 gotchas de seed concluídos em `c9a8e69` em 2026-11-18. [Compact Auditoria Oráculo](2026-11-18-05-compact-oraculo-sparks-aoe01-gotchas.md)

- Lote 4 de `paridade-trail3d-priority-v020` concluído em `a232bc5` em 2026-11-18. [Compact do Lote 4](2026-11-18-04-compact-lote4-trail3d-priority.md)

- Lote 3 de `paridade-trail3d-hdr-v020` concluído em `68d6cfe` em 2026-11-18. [Compact do Lote 3](2026-11-18-03-compact-lote3-trail3d-hdr.md)
- Lote 2 de `paridade-projectile-beaminside-v020` concluído em `c5fbe1c` em 2026-11-18. [Compact do Lote 2](2026-11-18-02-compact-lote2-beaminside.md)
- Lote 1 de `paridade-shockwave-randomness-v020` concluído em `a2a781b` em 2026-11-18. [Compact do Lote 1](2026-11-18-01-compact-lote1-shockwave-randomness.md)
