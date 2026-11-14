---
type: Rule
title: Roteamento de Modelo, Esforço e Anti-Burn por Tarefa
pinned: true
tier: semantic
applies_to: ["*"]
paths: ["task.md", "PLANO_VFX.md", ".ai/**/*"]
enforced_by: none
abstract: "Cada passo leva `rota:`; execução Inline-First (<=2 arquivos), checker Read-Only em 1 turno e tabela AA v5.0.1 calibrada por cotas (Hydrogen + Fable 5.2 + GPT-6.1 Sol)."
summary: "Roteamento Pareto-ótimo (AA v5.0.1) integrado ao pipeline-advisor e tools/dispatch.ps1: Inline-First, checker >= maker, anti-loop e proteção de cotas semanais."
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
- **Despacho Headless Claude + Codex (`tools/dispatch.ps1`):** Execução autônoma de subprocessos via Claude Code CLI (`fable`/`haiku`/`sonnet`) e Codex CLI (`gpt-6.1-sol`/`gpt-6.1-terra`/`gpt-6-luna`, exigindo `codex-cli >= 0.169.0`, com teto `high` para coders em `auto` e `xhigh`/`max` preservados no juiz). `Gemini 4 Hydrogen` fica restrito ao orquestrador/UI do Antigravity (`gemini` CLI está em `gemini-api-key` sem OAuth). O script consulta `advise.py --google 0 --json`, aplica guarda anti-inversão no juiz, modo read-only explícito (`-Role gate_judge_auditor` ou `-ReadOnly`: `--tools Read,Grep,Glob` no Claude e `-s read-only` no Codex), envelopes calibrados e failover em rate limit, auth ou `model_not_found`.
- **Execução `Inline-First` (Trava Anti-Burn #1):** Se o lote toca $\le 2$ arquivos com spec fechada (`leitura`, `busca`, `git`, `memoria`, `refator`, `js` simples, ou ajuste pós-BLOCK), o agente principal executa **inline** (aproveitando o KV-Cache já quente, sem spawnar `@maker`). Subagente `@maker` separado só entra em lotes > 50L ou > 2 arquivos.
- **Checker Estático em 1 Turno (Trava Anti-Burn #2):** O implementador roda o portão CMake (`rtk err`) e entrega a saída literal vermelha/verde + prova do mutante. O `@checker` audita `git diff` + evidência em **1 único turno Read-Only**, sem recompilar C nem rodar loop de mutantes no terminal.
- **Teto de 1 Reauditoria (Trava Anti-Burn #3):** Máximo 1 chamada ao `@checker` por lote. Se der `BLOCK` apenas por lacuna de teste, documentação ou 1 mutante pontual, o `@manager` corrige inline, prova a morte do mutante no terminal e fecha sem reabrir o `@checker`.
</routing_mechanism>

<routing_table>
Todo passo de plano ou contrato recebe `rota: <nome>`. Papéis mapeados ao catálogo AA v5.0.1 (`pipeline-advisor`, modo `subscription`, `Gemini 4 Carbon` indisponível). Se uma cota cair para zona amarela/vermelha, `advise.py` aplica os desvios mantendo a regra de **juiz $\ge$ implementador**:

| rota | Papel (`advise.py`) / Quando | maker (ou inline) | checker (1 turno estático) |
|---|---|---|---|
| `leitura` / `busca` | `bulk_mechanical_worker` (`-ReadOnly`): `/add`, `@scout`, grep ($\le 2$ arq: inline) | `Gemini 4 Hydrogen (low)` (36 Eng) ou `Haiku 5.5 (low)` (27 Eng) | nenhum / portão |
| `git` / `cmake` | `terminal_automation_agent`: commit, CMake, ctest (read-write) | `GPT-6.1 Sol (high)` (55 Eng) ou inline | portão |
| `memoria` | `memory_compactor`: `/compact`, `PROJECT_MEMORY.md`, `task.md`, sessão | `GPT-6.1 Sol (medium)` (52 Eng, Slop 10) ou `low` (43 Eng) | nenhum |
| `bootstrap` | `/bootstrap-memory`, indexação L0/L1 | `Gemini 4 Hydrogen (high)` (57 Eng) ou `Fable 5.2 (low)` (62 Eng) | n/a |
| `refator` / `maker-sol` | refatoração local coberta pelo portão (`check_rules`) | `Gemini 4 Hydrogen (high)` (57 Eng) ou `GPT-6.1 Sol (high)` (55 Eng) | `Fable 5.2 (low)` (62 Eng) |
| `js` | `standard_feature_coder`: `web/*.js`, painel, máquinas de estado, testes Web/Python | `Gemini 4 Hydrogen (high)` (UI) ou `GPT-6.1 Sol (high)` (55 Eng, headless) | `GPT-6.1 Sol (xhigh)` (57 Eng) ou `Fable 5.2 (low)` (62 Eng)* |
| `visual` | `multimodal_visual_inspector`: PNGs Godot vs Wasm, CSS 3D (`web/shell.html`), palco/tira | `Gemini 4 Hydrogen (high)` (57 Eng, Omni 44, UI/Antigravity) | `Fable 5.2 (medium)` (65 Eng) |
| `gpu-cor` / `runtime-comparador` | `systems_critical_coder`: C99/GPU, shader, partículas 3D, glow, comparador runtime | `Fable 5.2 (medium)` (65 Eng; `F60%` → `low` 62 Eng; `F95%` → `Sol xhigh`) | `Fable 5.2 (medium)` (65 Eng) ou `high` (70 Eng) |
| `critico` | `systems_critical_coder`: cor vs Godot, memória wasm, servidor/protocolo, parser | `Fable 5.2 (medium)` (65 Eng; `F60%` → `low` 62 Eng) | `Fable 5.2 (high)` (70 Eng) |
| `oraculo` / `diagnostico` | `deep_oracle_reflect`: fixture/tolerância Godot, divergência de cor/forma | `Fable 5.2 (high)` (70 Eng; `C:10%/F95%` → `Hydrogen xhigh` 60 Eng) | `Fable 5.2 (high)` (70 Eng) |
| `contrato` | `architect_planner`: planejar fase, escrever contrato (`C-xx`/`T-xx`) | `Fable 5.2 (medium)` (65 Eng; `F60%` → `low` 62 Eng) | n/a |
| `reflexao` | `deep_oracle_reflect`: `/reflect` | `Fable 5.2 (high)` (70 Eng) | n/a |

*\*Nota anti-inversão:* quando `O:25%` rebaixar `gate_judge_auditor` para `GPT-6.1 Sol (medium)` (52 Eng), **não** o use para julgar código `Hydrogen high` (57 Eng) ou `Fable` (62/65 Eng): promova o `@checker` para `Fable 5.2 (low/medium/high)`.
</routing_table>

<routing_rules>
1. **Oráculo acima do implementador (Anti-Inversão):** quem escreve o oráculo ou audita (`@checker`) roda com Engineering Index pelo menos igual (preferencialmente um degrau acima) do implementador. Se `advise.py` rebaixar o juiz por cota amarela abaixo do maker ativo, escale o juiz para `Fable 5.2` (`low`/`medium`/`high`).
2. **Banimentos e Descontinuados AA v5.0.1:**
   - Proibido `Claude Fable 5.2 (xhigh)` (`banido`, empata em 70 Eng com `high`) e `Fast Mode`.
   - Proibido `Gemini 3.8 Flash` como Juiz de Portão / Orquestrador (`banido_como_juiz`) e `Gemini 4 Argon (high)` (`banido`, Slop 65) / `Argon (medium)` (`condicional`, sem índice). Na UI do Antigravity e como despachante padrão, use **`Gemini 4 Hydrogen (high)`** (57 Eng; `G:25%` → `medium` 49 Eng; `G:10%` → `GPT-6.1 Sol medium` 52 Eng).
   - `Claude Sonnet 5.5` está marcado como `obsoleto` no catálogo v2.1.0 (33–58 Eng, Omni 19–30); o modo `auto` de `tools/dispatch.ps1` **não** usa mais `sonnet` como padrão (mantido apenas se passado explicitamente).
   - `Claude Fable 5.2 (max)` (`restrito`, 73 Eng) exige autorização explícita do usuário.
3. **Regra Anti-Loop de Passos (Pareto):** em tarefas multi-arquivo ambiguas, não deixe `Hydrogen` ou `Haiku` girarem acima de 40–60 passos nem suba esforço para `max`/`xhigh` por reflexo: escale para `Fable 5.2 (low/medium)`.
4. **Calibração Headless e Assimetria de Reset:** no Codex CLI (`>= 0.169.0`) com conta ChatGPT Plus, `GPT-6.1 Sol` usa o slug `gpt-6.1-sol` (versões antigas `< 0.167` recebiam `400 model_not_found`). Quando a cota semanal OpenAI estiver baixa (`<= 25%` com dias até o reset) e Anthropic tiver folga, poupe `Sol` como failover e roteie auditoria/código headless por `Fable` + `Hydrogen` na UI.
5. **Teto de Contexto e Registro:** no `GPT-6.1 Sol`, manter sessões `< 272K` via `/compact`. Ao fechar cada lote, anotar na sessão `rota`, modelo/esforço e rodadas.
</routing_rules>
