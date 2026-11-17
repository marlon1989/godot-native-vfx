---
date: 2026-11-17
route: memoria
role: memory_compactor
from_agent: compact (GPT-6.1 Sol medium)
workstream_id: esteira-codex-gemini
terminal_state: completed
last_commit: 073f9dc
abstract: "Codex + Gemini sem Claude Code (f9215a6); dispatch enxuto (073f9dc), smoke 5.105 tokens e portão 94/94 + 2/2."
---

# Compact — Esteira Codex + Gemini e despachante enxuto

## Reestruturação da esteira

[measured] `f9215a6` (`chore(pipeline): reestruturar esteira para Codex + Gemini sem Claude Code`), 7 arquivos `+123/-177`: removeu Claude Code (`Anthropic: false` em `pipeline-advisor/resources/access_profile.json`); `advise.py` honra `providers_available` no roteamento e `--matrix`; `SKILL.md` atualizado.

[measured] Divisão AA v5.0.1:

- Antigravity: `Gemini 4 Hydrogen` high `57 Eng`/`236 tps` para orquestrador/JS/visual/contrato; xhigh `60 Eng`/`Omni 46` para oráculo/auditoria crítica; low `36 Eng` para scout. `Argon medium` condicional multimodal/fallback; `Argon high` banido por Slop `65`/Transp `15`/`28.6m`; `3.8 Flash` banido como juiz; `Carbon` indisponível.
- Codex CLI: `GPT-6.1 Sol` xhigh `57 Eng`/`Slop 10` para crítico/auditor Read-Only; high `55 Eng` para coder/terminal; medium `52 Eng`/`Org 65`/`3.8m` para `/compact`; max `59 Eng`. `Terra` restrito por `Omni 28-30 < 35`; `Luna` mecânico.

## Auditoria e portão da reestruturação

[measured] Auditoria live pre-fix `f9215a6`: `task-384`, `Sol xhigh`, `95.104` tokens, `BLOCK`. Os 6 achados foram corrigidos antes de `f9215a6`:

- 3 Alta em `tools/dispatch.ps1`: `-MakerEng` anti-inversão; piso 57 C99 em `O:25%` com handoff Hydrogen; veto explícito terra/luna em papéis estritos.
- 2 Média: juiz Hydrogen xhigh em oráculo no `model-routing.md`; bloco histórico marcado em ADR `0003`.
- 1 Baixa: justificativa exata Argon high.

[measured] Portão `task-397`: desktop `94/94 PASS` (`149.98s`), web `2/2 PASS` (`1.46s`), `check_rules` `0` violações, `test_git_check` `2 OK` (`0.369s`).

## Boot enxuto e diff inline

[measured] `073f9dc` (`perf(dispatch): ativar boot enxuto e diff inline no Codex CLI`), `tools/dispatch.ps1` `+45/-7`.

[measured] Investigação `task-428`: baseline `19.290` `input_tokens` vs `15.952` (`-3.338`, `-17.3%`) sem config/plugins/apps. `task-437` provou `-c windows.sandbox="elevated"` obrigatório com `--ignore-user-config -s read-only`: sem ele, `git status` falhou com `Rejected: blocked by policy`. `--enable omit_skill_descriptions` baixou 2 turnos de `32.032` para `29.572` `input_tokens`.

[measured] Aplicados `--ephemeral`, flags enxutas, veto a `graphify`/`tokensave`/`caveman` e `Get-AuditDiffContext` inline (`30.000` chars, checa `$LASTEXITCODE` exit `2`, avisa sobre `??` não rastreados).

[measured] Smoke live enxuto `task-446`, `Sol low`, `gate_judge_auditor`: **`5.105` tokens** em 1 passada, vs `49.775` / `95.104` anteriores. Correções finais + 5 guardas OK.

[measured] Portão `task-453` em `073f9dc`: desktop `94/94 PASS` (`151.90s`), web `2/2 PASS` (`1.44s`), `check_rules` `0` violações, `test_git_check` `2 OK` (`0.359s` pre-commit; `0.779s` pós-commit).

## Estado e pendência

[measured] Cabeça `073f9dc` após `f9215a6` e `425c91b`. `.claude/commands/` permanece `untracked` fora dos commits; decisão do usuário pendente junto a `graphify-out/`.

Os portões acima são evidências fornecidas para os commits indicados. Este `/compact` altera somente memória; verifica limites e integridade documental com Python e `git diff --check`.

<verbatim_residue>
- `f9215a6`
- `073f9dc`
- `--ignore-user-config -s read-only`
- `-c windows.sandbox="elevated"`
- `--enable omit_skill_descriptions`
- `--ephemeral`
- `Get-AuditDiffContext`
</verbatim_residue>
