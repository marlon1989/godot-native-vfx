# Triunvirato de automação headless com escalação dinâmica e failover inter-provedor

---
type: Decision
title: "Triunvirato de automação headless com escalação dinâmica e failover inter-provedor"
tier: semantic
applies_to: ["tools/**/*", "task.md", ".ai/**/*"]
paths: ["tools/dispatch.ps1", ".ai/_rules/model-routing.md"]
enforced_by: none
abstract: "Eliminação do humano como clipboard: Antigravity (Hydrogen na UI) despacha subagentes headless via tools/dispatch.ps1 para Claude CLI (Fable/Haiku) e Codex CLI (gpt-6.1-sol/terra, gpt-6-luna), com advise.py --google 0 e failover."
summary: "Decisão de 2026-11-11 (atualizada em 2026-11-14): Gemini 4 Hydrogen fica restrito ao orquestrador/UI do Antigravity; tools/dispatch.ps1 roteia apenas Claude + Codex via advise.py --google 0, evita inversão de juiz e faz failover em rate limit, auth e model_not_found."
evidence_count: 12
supporting_sessions: [2026-11-11-04, 2026-11-11-05, 2026-11-11-06, 2026-11-11-07, 2026-11-11-08, 2026-11-12-03, 2026-11-12-04, 2026-11-12-06, 2026-11-12-07, 2026-11-12-08, 2026-11-14-01]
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

## Decisão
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
