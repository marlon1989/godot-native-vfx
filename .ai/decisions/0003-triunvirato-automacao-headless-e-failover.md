---
type: Decision
title: "Triunvirato de automação headless com escalação dinâmica e failover inter-provedor"
tier: semantic
applies_to: ["tools/**/*", "task.md", ".ai/**/*"]
paths: ["tools/dispatch.ps1", ".ai/_rules/model-routing.md"]
enforced_by: none
abstract: "Eliminação do humano como clipboard: Antigravity despacha subagentes via tools/dispatch.ps1 para Claude CLI (Fable/Haiku), Codex CLI (gpt-6.1-sol/terra/gpt-6-luna) e Gemini CLI (Hydrogen), com roteamento AA v5.0.1 por cota e failover."
summary: "Decisão de 2026-11-11 (atualizada em 2026-11-13 para AA v5.0.1): o Antigravity orquestra subprocessos via advise.py, preserva xhigh/max no Codex, evita inversão de juiz e faz failover entre Anthropic, Google e OpenAI."
evidence_count: 11
supporting_sessions: [2026-11-11-04, 2026-11-11-05, 2026-11-11-06, 2026-11-11-07, 2026-11-11-08, 2026-11-12-03, 2026-11-12-04, 2026-11-12-06, 2026-11-12-07, 2026-11-12-08]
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

# Triunvirato de automação headless com escalação dinâmica e failover inter-provedor

## Contexto e Fricção Superada
Até 2026-11-10, o desenvolvedor atuava manualmente como intermediário de clipboard entre o orquestrador (Antigravity/Gemini) e os agentes de implementação (Claude Code e Codex). Isso gerava fricção cognitiva, atraso de ciclo e vulnerabilidade quando a janela de 5h do Claude Pro era atingida.

## Decisão
1. **Execução Headless Direta:** O Antigravity executa os modelos diretamente em subprocessos de background via `tools/dispatch.ps1`, eliminando a necessidade de copiar/colar em interfaces externas.
2. **Shims Globais:** Os executáveis oficiais de Claude Code, Codex e Gemini CLI são expostos globalmente no `%PATH%` via `AppData\Roaming\npm\` (`claude.ps1`, `codex.ps1`, `gemini.ps1`).
3. **Escalação Bidimensional (Modelo x Esforço — AA v5.0.1):**
   - Tarefas mecânicas / `@scout`: `Gemini 4 Hydrogen (low)` ou `Claude Haiku 5.5 (low)`.
   - JS / painel / testes / visual / portão: `Gemini 4 Hydrogen (high)` (regra anti-loop: > 40–60 passos escala para `Fable low/medium`).
   - Contratos e código crítico C99/GPU: `Claude Fable 5.2 (medium)` (`F60%` → `low`); `/reflect` e oráculo Godot: `Fable 5.2 (high)`.
   - Auditoria e `/compact`: `GPT-6.1 Sol (xhigh/medium)` com esforço preservado (`xhigh`/`max` no Codex CLI, sem achatar para `high`) e guarda anti-inversão (se `O:25%` rebaixar para `Sol medium`, `Eng 52`, promove o auditor para `Fable low/medium`).
   - Banidos/obsoletos: `Fable xhigh`, `Gemini 3.8 Flash` como juiz, `Gemini 4 Argon (high/medium)`, `Claude Sonnet 5.5` (`obsoleto`) e `Gemini 4 Carbon` (`unavailable`).
4. **Roteamento Auto por Cota e Failover em Cadeia:**
   Em modo `auto`, o `tools/dispatch.ps1` resolve o papel (via `-Role` ou classificação do prompt), consulta `pipeline-advisor/scripts/advise.py --json` com as cotas passadas (`-GoogleQuota`, `-OpenAIQuota`, `-ClaudeQuota`, `-FableUsed`), aplica a guarda anti-inversão em `gate_judge_auditor` e aciona failover automático em rate limit (`fable -> hydrogen -> sol`, `hydrogen -> fable -> sol`, `sol -> hydrogen -> fable`).

## Consequência Aceita
O orquestrador passa a atuar como juiz rigoroso de portão e mutações, enquanto os executores trabalham de forma autônoma e assíncrona.
