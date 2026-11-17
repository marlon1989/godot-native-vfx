# Triunvirato de automação headless com escalação dinâmica e failover inter-provedor

---
type: Decision
title: "Triunvirato de automação headless com escalação dinâmica e failover inter-provedor"
tier: semantic
applies_to: ["tools/**/*", "task.md", ".ai/**/*"]
paths: ["tools/dispatch.ps1", ".ai/_rules/model-routing.md"]
enforced_by: none
abstract: "Dual-Engine AA v5.0.1 sem Claude Code: Antigravity (Gemini 4 Hydrogen/Argon condicional) + Codex CLI headless (GPT-6.1 Sol/Terra/Luna) via tools/dispatch.ps1 e advise.py --google 0."
summary: "Decisão de 2026-11-11 (reestruturada em 2026-11-17 sem Claude Code): Gemini 4 Hydrogen/Argon condicional operam no Antigravity; tools/dispatch.ps1 roteia Codex CLI via advise.py --google 0, evita inversão de juiz e entrega handoff para Antigravity em falhas de cota."
evidence_count: 13
supporting_sessions: [2026-11-11-04, 2026-11-11-05, 2026-11-11-06, 2026-11-11-07, 2026-11-11-08, 2026-11-12-03, 2026-11-12-04, 2026-11-12-06, 2026-11-12-07, 2026-11-12-08, 2026-11-13-01, 2026-11-14-01]
valid_from: 2026-11-11T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
  similarity_candidate: []
cites: [_rules/model-routing.md, _rules/test-policy.md]
cited_by: []
---

## Contexto e Fricção Superada
Até 2026-11-10, o desenvolvedor atuava manualmente como intermediário de clipboard entre o orquestrador (Antigravity/Gemini) e os agentes de implementação (Claude Code e Codex). Isso gerava fricção cognitiva, atraso de ciclo e vulnerabilidade quando a janela de 5h do Claude Pro era atingida.

## Decisão Original (2026-11-11 — Histórica, superada pela seção de 2026-11-17)

> *Nota de ciclo de vida:* esta seção registra a decisão histórica do triunvirato Claude + Codex + Antigravity e foi **substituída integralmente** por `## Reestruturação 2026-11-17 — Dual-Engine sem Claude Code` abaixo.
1. **Execução Headless Claude + Codex:** O Antigravity (`Gemini 4 Hydrogen` na UI/orquestração/inspeção visual) executa subagentes de terminal em background via `tools/dispatch.ps1` usando apenas Claude Code CLI e Codex CLI (`gemini` CLI está em modo `gemini-api-key`, fora do plano de assinatura).
2. **Shims Globais:** Os executáveis oficiais de Claude Code e Codex CLI são expostos globalmente no `%PATH%` via `AppData\Roaming\npm\` (`claude.ps1`, `codex.ps1`).
3. **Escalação Bidimensional (Modelo x Esforço — AA v5.0.1):**
   - Tarefas mecânicas / `@scout`: `Gemini 4 Hydrogen (low)` (UI) ou `Claude Haiku 5.5 (low)` / `gpt-6-luna (low)` (headless).
   - JS / painel / testes / visual / portão: `Gemini 4 Hydrogen (high)` (UI; regra anti-loop: > 40–60 passos escala para `Fable low/medium`) ou `GPT-6.1 Sol (high)` (55 Eng, headless; `xhigh` preservado para `gate_judge_auditor`).
   - Contratos e código crítico C99/GPU: `Claude Fable 5.2 (medium)` (`F60%` → `low`); `/reflect` e oráculo Godot: `Fable 5.2 (high)`.
   - Auditoria e `/compact`: `GPT-6.1 Sol` usa o slug `gpt-6.1-sol` na conta ChatGPT Plus (`codex-cli >= 0.169.0`, preservando `xhigh`/`max`) e guarda anti-inversão (se `O:25%` rebaixar para `Sol medium`, `Eng 52`, promove o auditor para `Fable low/medium`).
   - Banidos/obsoletos: `Fable xhigh`, `Gemini 3.8 Flash` como juiz, `Gemini 4 Argon (high/medium)`, `Claude Sonnet 5.5` (`obsoleto`) e `Gemini 4 Carbon` (`unavailable`).
4. **Roteamento Auto por Cota, Read-Only Explícito e Failover em Cadeia:**
   Em modo `auto`, o `tools/dispatch.ps1` resolve o papel para seleção de modelo (via `-Role` ou classificação do prompt), consulta `pipeline-advisor/scripts/advise.py --google 0 --json`, aplica teto `high` em `standard_feature_coder`/`terminal_automation_agent`, aplica guarda anti-inversão em `gate_judge_auditor` e aciona failover em rate limit, auth ou `model_not_found` (`fable -> sol -> haiku`, `sol -> fable -> haiku`, `haiku -> fable -> sol`, respeitando teto `high` no fallback `fable`). Modo read-only (`--tools Read,Grep,Glob --strict-mcp-config` no Claude e `-s read-only` no Codex) e contrato de auditor são ativados apenas por `-Role gate_judge_auditor` ou `-ReadOnly` explícitos.

## Consequência Aceita
O orquestrador passa a atuar como juiz rigoroso de portão e mutações, enquanto os executores trabalham de forma autônoma e assíncrona.

## Revalidação 2026-11-14

[measured] `90282db`: arrays `[string[]]` em `tools/dispatch.ps1:194,224` corrigem unboxing unitário no pwsh; smoke `codex exec -Role standard_feature_coder` OK (5.900 tokens). Lote 1B via dispatch: GPT-6.1 Sol high; auditorias 1A/1B `gate_judge_auditor`, gpt-6.1-sol xhigh read-only: APPROVE. Evidências históricas fornecidas pelo usuário em `.ai/sessions/2026-11-14-01-compact-lote1-sincronia.md`.

## Reestruturação 2026-11-17 — Dual-Engine sem Claude Code (Codex CLI + Gemini Antigravity)

1. **Remoção do Provedor Anthropic:** Usuário perdeu acesso ao Claude Code. `pipeline-advisor/resources/access_profile.json` define `providers_available.Anthropic = false` (com `Gemini 4 Carbon` ainda indisponível) e `scripts/advise.py` honra `providers_available` tanto no roteamento pontual quanto no `--matrix`.
2. **Divisão Empírica (AA v5.0.1):**
   - **Gemini Antigravity (UI / inline / subagentes nativos):** `Gemini 4 Hydrogen (high)` (57 Eng, FC 36.3%, TB 54.0%, Omni 44, 6.0m, 236 tok/s) opera como orquestrador, planejador, feature coder JS/refactor e inspetor multimodal; `Hydrogen (xhigh)` (60 Eng, FC 39.0%, Omni 46, 13.0m) assume `deep_oracle_reflect` e auditoria cruzada crítica; `Hydrogen (low)` (36 Eng, 1.3m) faz `@scout`/busca; `Gemini 4 Argon (medium)` fica condicional (multimodal/fallback emergencial com portão obrigatório) e `Argon (high)` permanece banido (`Slop 65`, `28.6m`).
   - **Codex CLI (`tools/dispatch.ps1`, `codex-cli >= 0.169.0`):** `GPT-6.1 Sol` (`xhigh` 57 Eng / `Slop 10` / `Transp 78`) assume `systems_critical_coder` (revisado por `Hydrogen xhigh` ou `Sol max`) e `@checker` Read-Only (`-s read-only`); `Sol (high)` (55 Eng, 6.6m) faz feature/terminal headless; `Sol (medium)` (52 Eng, `Org 65`, 3.8m) faz `/compact`. `GPT-6.1 Terra` (`Omni 28–30 < 35`) é restrito a fallback não-estrito (`standard_feature_coder`, `terminal_automation_agent`, `bulk_mechanical_worker`), proibido em auditoria ou código crítico.
3. **Anti-Inversão & Handoff:** Como `O:25%` rebaixa `advise.py` para `Sol (medium)` (`52 Eng`) em `gate_judge_auditor`, `tools/dispatch.ps1` mantém `Sol (high/xhigh)` ou sinaliza handoff para `Gemini 4 Hydrogen (high/xhigh)` no Antigravity se OpenAI falhar/esgotar cota.
