# `.ai/sessions/` — Arquivo Histórico de Sessões (Episodic Tier)

> **REGRA DE OURO:** NUNCA carregue `.ai/sessions/` na íntegra em uma sessão normal.
> Esta pasta só é lida pelo comando `/reflect` (executado pelo **Claude Opus 5.5**) ou sob demanda via `reload context` / retomada de `newer_unended_session` (`#1512`, `#1803`).
> Sessões > 30 dias passam por **Tier-Down Extrativo A2**: preservam `abstract:` (L0 ≤ 256B), `summary:` (L1 ≤ 500B) e `keep_tokens` / `<verbatim_residue>`, e podam a narrativa longa (`compacted: true` é terminal e imune a evicção acidental — `#1632`).
