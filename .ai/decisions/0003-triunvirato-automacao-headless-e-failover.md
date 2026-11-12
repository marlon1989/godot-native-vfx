---
type: Decision
title: "Triunvirato de automação headless com escalação dinâmica e failover inter-provedor"
tier: semantic
applies_to: ["tools/**/*", "task.md", ".ai/**/*"]
paths: ["tools/dispatch.ps1", ".ai/_rules/model-routing.md"]
enforced_by: none
abstract: "Eliminação do humano como clipboard: Antigravity despacha subagentes via tools/dispatch.ps1 para Codex CLI (Sol/Terra) e Claude CLI (Fable/Sonnet) com failover em rate limit."
summary: "Decisão de 2026-11-11 aprovada pelo usuário: o Antigravity orquestra subprocessos sem intervenção manual, escala modelo e esforço pela matriz 2D (AA v5.0.1) e faz failover automático entre Anthropic e OpenAI."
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
2. **Shims Globais:** O executável oficial do Claude Code é exposto globalmente no `%PATH%` via `AppData\Roaming\npm\claude.cmd` e `claude.ps1`, alinhado com o `codex.cmd`.
3. **Escalação Bidimensional (Modelo x Esforço):**
   - Tarefas mecânicas / Ponytail: `low` a `medium` (Haiku / Luna / Terra).
   - Física 3D contínua / C99 / Matemática analítica: `high` no GPT-6.1 Sol (Codex).
   - Arquitetura, design, reflexão e regras estritas: `high` no Claude Fable 5.2.
   - Banidos `Fable xhigh` (platô medido no AA v5.0.1) e `Gemini 3.8 Flash (high)` como Juiz/Orquestrador (Slop alto); na UI do Antigravity, usar `Gemini 4 Argon (medium)`.
4. **Roteamento Auto e Failover em Cadeia (`fable -> sonnet -> sol`):**
   Em modo `auto`, o `tools/dispatch.ps1` prioriza o Claude Code CLI (`fable` para arquitetura/oráculo/crítico e `sonnet` para implementação geral, aproveitando a cota semanal Pro) e aciona failover automático em cadeia (`fable -> sonnet -> sol`) ao detectar limite de sub-cota ou janela de 5h.

## Consequência Aceita
O orquestrador passa a atuar como juiz rigoroso de portão e mutações, enquanto os executores trabalham de forma autônoma e assíncrona.
