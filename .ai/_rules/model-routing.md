---
type: Rule
title: Roteamento de Modelo, Esforço e Anti-Burn por Tarefa
pinned: true
tier: semantic
applies_to: ["*"]
paths: ["task.md", "PLANO_VFX.md", ".ai/**/*"]
enforced_by: none
abstract: "Cada passo leva `rota:`; execução Inline-First (<=2 arquivos), checker Read-Only estático em 1 turno e tabela Fable 5.2 + GPT-6.1 Sol."
summary: "Roteamento Pareto-ótimo (Engineering Index x Custo x Tempo) com travas Anti-Burn (-75% tokens): Inline-First, checker sem rebuilds e teto de 1 reauditoria."
evidence_count: 15
supporting_sessions: [2026-11-04-03, 2026-11-04-04, 2026-11-07-01, 2026-11-07-04, 2026-11-07-05, 2026-11-07-06, 2026-11-07-07, 2026-11-07-08, 2026-11-10-02, 2026-11-10-04, 2026-11-11-06, 2026-11-11-07, 2026-11-11-08, 2026-11-12-03, 2026-11-12-08]
generated:
  by: agent:claude-fable-5-2
  at: 2026-11-10T00:00:00Z
valid_from: 2026-11-10T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites:
  - _rules/test-policy.md
cited_by: []
---

# Roteamento de Modelo, Esforço e Anti-Burn por Tarefa

<routing_mechanism>
- Autoriza o `@manager` a passar `model` e `effort` na chamada do subagente (vencendo o frontmatter de `~/.claude/agents/*.md`).
- **Despacho Headless Triunvirato (`tools/dispatch.ps1`):** Execução autônoma de subprocessos via Codex CLI (`gpt-5.6-sol`/`terra`) e Claude Code CLI (`claude-fable-5-2`/`sonnet`/`haiku`), com escalação dinâmica e failover automático de provedor em rate limit.
- **Execução `Inline-First` (Trava Anti-Burn #1):** Se o lote toca $\le 2$ arquivos com spec fechada (`leitura`, `busca`, `git`, `memoria`, `refator`, `js` simples, ou ajuste pós-BLOCK), o agente principal executa **inline** (aproveitando o KV-Cache já quente, sem spawnar `@maker`). Subagente `@maker` separado só entra em lotes > 50L ou > 2 arquivos.
- **Checker Estático em 1 Turno (Trava Anti-Burn #2):** O implementador roda o portão CMake (`rtk err`) e entrega a saída literal vermelha/verde + prova do mutante. O `@checker` audita `git diff` + evidência em **1 único turno Read-Only**, sem recompilar C nem rodar loop de mutantes no terminal.
- **Teto de 1 Reauditoria (Trava Anti-Burn #3):** Máximo 1 chamada ao `@checker` por lote. Se der `BLOCK` apenas por lacuna de teste, documentação ou 1 mutante pontual, o `@manager` corrige inline, prova a morte do mutante no terminal e fecha sem reabrir o `@checker`.
</routing_mechanism>

<routing_table>
Todo passo de plano ou contrato recebe `rota: <nome>`. Equivalência entre provedores: na faixa econômica use `GPT-6.1 Sol` ($2/$10, cache $0.10/M, ctx < 272K) ou `Claude Haiku 5.5`; na faixa de engenharia/GPU use `Claude Fable 5.2` ($8/$40, cache $0.20/M).

| rota | Quando | maker (ou inline) | checker (1 turno estático) |
|---|---|---|---|
| `leitura` / `busca` / `git` | `/add`, `@scout`, commit, CMake (`<= 2` arq: inline) | `GPT-6.1 Sol (low)` ou `Haiku 5.5 (low)` | nenhum / portão |
| `memoria` | `/compact`, `PROJECT_MEMORY.md`, `task.md`, sessão | `GPT-6.1 Sol (medium)` ou `Haiku 5.5 (medium)` | nenhum |
| `bootstrap` | `/bootstrap-memory`, indexação L0/L1 | `GPT-6.1 Sol (high)` ou `Fable 5.2 (low)` | n/a |
| `refator` | refatoração local coberta pelo portão (`check_rules`) | `GPT-6.1 Sol (high)` ou `Fable 5.2 (low)` | `Claude Fable 5.2 (low)` (62 Eng) |
| `js` | `web/*.js`, painel, máquinas de estado | `GPT-6.1 Sol (xhigh)` ou `Fable 5.2 (low)` | `Claude Fable 5.2 (medium)` (65 Eng) |
| `visual` | inspeção visual de PNGs Godot vs Wasm / UI | `Gemini 4 Argon (medium)` (até 30/11/26) | `Claude Fable 5.2 (medium)` (65 Eng) |
| `gpu-cor` | C de GPU, shader, partículas 3D, glow, linear/HDR | `Claude Fable 5.2 (low)` (62 Eng) | `Claude Fable 5.2 (medium)` (65 Eng) |
| `critico` | cor vs Godot, memória wasm, servidor/protocolo, parser | `Claude Fable 5.2 (medium)` (65 Eng) | `Claude Fable 5.2 (high)` (70 Eng) |
| `oraculo` / `diagnostico` | fixture/tolerância Godot, divergência de cor/forma | `Claude Fable 5.2 (high)` (70 Eng) | `GPT-6.1 Sol (max)` ou `Fable 5.2 (high)` |
| `contrato` | planejar fase, escrever contrato (C-xx/T-xx) | `Claude Fable 5.2 (medium)` (`@manager`) | n/a |
| `reflexao` | `/reflect` | `Claude Fable 5.2 (high)` | n/a |
</routing_table>

<routing_rules>
1. **Oráculo acima do implementador:** quem escreve o oráculo ou audita (`@checker`) roda pelo menos um degrau de Engineering Index acima de quem implementa (ex.: Sol 55–57 → Fable low 62 → Fable medium 65 → Fable high 70).
2. **Banimentos por desperdício e Slop medido (AA v5.0.1):**
   - Proibido `Claude Fable 5.2 (xhigh)` (empata em 70 Eng com `high`, custando +$5.75 e +9 min) e `Fast Mode` ($16/$80).
   - Proibido `Gemini 3.8 Flash (high)` como Juiz de Portão / Orquestrador (alto índice de Slop e overthinking prolixo). Na UI do Antigravity, usar `Gemini 4 Argon (medium)` como despachante/orquestrador quando a cota nativa de Claude/GPT estiver restrita.
   - Proibido `Gemini 4 Argon (high)` (~125k tokens/tarefa, 28.9 min, Slop 65). Usar Argon apenas em `medium`.
   - `Claude Fable 5.2 (max)` (73 Eng, $26.54, 44.6 min) exige autorização explícita do usuário.
3. **Teto de Contexto no `GPT-6.1 Sol`:** manter sessões < 272K tokens via `/compact` para preservar a tarifa base ($2/$10 e cache $0.10/M). No Codex (janela de 5h), preferir `medium`/`high` (~13k–23k tok) e evitar `max` (~68k tok) em loops iterativos.
4. **Nunca descer o checker** de `critico` abaixo de `Fable 5.2 (medium/high)` para pagar economia do maker.
5. **Registro enxuto:** ao fechar cada lote, anotar na sessão `rota`, modelo/esforço e rodadas.
</routing_rules>
