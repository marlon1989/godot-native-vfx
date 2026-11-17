---
type: Rule
title: Roteamento de Modelo, Esforço e Anti-Burn por Tarefa
pinned: true
tier: semantic
applies_to: ["*"]
paths: ["task.md", "PLANO_VFX.md", ".ai/**/*"]
enforced_by: none
abstract: "Cada passo leva `rota:`; execução Inline-First (<=2 arquivos), checker Read-Only em 1 turno e tabela AA v5.0.1 Dual-Engine (Gemini 4 Hydrogen/Argon condicional + GPT-6.1 Sol)."
summary: "Roteamento Pareto-ótimo (AA v5.0.1) sem Claude Code: Gemini 4 Hydrogen (Antigravity UI/subagentes) + Codex CLI (tools/dispatch.ps1 com GPT-6.1 Sol), revisao cruzada e anti-burn."
evidence_count: 16
supporting_sessions: [2026-11-04-03, 2026-11-04-04, 2026-11-07-01, 2026-11-07-04, 2026-11-07-05, 2026-11-07-06, 2026-11-07-07, 2026-11-07-08, 2026-11-10-02, 2026-11-10-04, 2026-11-11-06, 2026-11-11-07, 2026-11-11-08, 2026-11-12-03, 2026-11-12-08, 2026-11-13-01]
generated:
  by: agent:gemini-4-hydrogen
  at: 2026-11-17T00:00:00Z
valid_from: 2026-11-17T00:00:00Z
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
- **Esteira Dual-Engine (Gemini Antigravity + Codex CLI):** Sem acesso ao Claude Code/Anthropic, o projeto opera com **Gemini 4 Hydrogen** (e **Gemini 4 Argon `medium`** condicional) na UI, execução inline e subagentes nativos do Antigravity (`invoke_subagent` / `swarm`), e com **Codex CLI** (`codex-cli >= 0.169.0`: `gpt-6.1-sol`, `gpt-6.1-terra`, `gpt-6-luna`) no terminal headless via `tools/dispatch.ps1`.
- **Estado do CLI Gemini:** `gemini` CLI local usa `gemini-api-key` sem chave definida (`rc=41`), portanto `tools/dispatch.ps1` consulta `advise.py --google 0 --json` e despacha apenas Codex CLI, aplicando teto `high` em coders `Sol` (`6.6m`), guarda anti-inversão no juiz e handoff explícito para Antigravity se a cota OpenAI falhar.
- **Execução `Inline-First` (Trava Anti-Burn #1):** Se o lote toca $\le 2$ arquivos com spec fechada (`leitura`, `busca`, `git`, `memoria`, `refator`, `js` simples, ou ajuste pós-BLOCK), o orquestrador Antigravity executa **inline** (aproveitando o KV-Cache quente). Subagente separado (`invoke_subagent` ou `tools/dispatch.ps1`) entra em lotes > 50L, > 2 arquivos, C99 crítico (`Sol xhigh`) ou auditoria cruzada.
- **Checker Estático em 1 Turno (Trava Anti-Burn #2):** O implementador roda o portão CMake e entrega a saída literal vermelha/verde + prova do mutante. O `@checker` audita `git diff` + evidência em **1 único turno Read-Only** (`-s read-only` no Codex ou subagente read-only no Antigravity), sem recompilar C nem rodar loop de mutantes.
- **Teto de 1 Reauditoria (Trava Anti-Burn #3):** Máximo 1 chamada ao `@checker` por lote. Se der `BLOCK` apenas por lacuna de teste, doc ou 1 mutante pontual, corrija inline, prove a morte do mutante no terminal e feche sem reabrir o `@checker`.
</routing_mechanism>

<routing_table>
Todo passo recebe `rota: <nome>`. Papéis calibrados no catálogo AA v5.0.1 (`pipeline-advisor`, `Anthropic: false`, `Gemini 4 Carbon` indisponível). Mantém revisão cruzada e **juiz $\ge$ implementador**:

| rota | Papel (`advise.py`) / Quando | maker (inline / UI / CLI) | checker (1 turno estático) |
|---|---|---|---|
| `leitura` / `busca` | `bulk_mechanical_worker`: `/add`, `@scout`, grep ($\le 2$ arq: inline) | `Hydrogen (low)` (36 Eng, 1.3m, 186tps) ou `GPT-6 Luna (low)` (19 Eng, CLI) | nenhum / portão |
| `git` / `cmake` | `terminal_automation_agent`: commit, CMake, ctest | `Hydrogen (high)` (57 Eng, TB 54%) ou `GPT-6.1 Sol (high)` (55 Eng, `G:25%`) | portão |
| `memoria` | `memory_compactor`: `/compact`, `PROJECT_MEMORY.md`, `task.md`, sessão | `GPT-6.1 Sol (medium)` (52 Eng, Omni 40, Slop 10, Org 65, 3.8m, CLI) | nenhum |
| `bootstrap` / `contrato` | `architect_planner`: L0/L1, planejar fase, escrever contrato (`C-xx`/`T-xx`) | `Hydrogen (high)` (57 Eng, Omni 44) ou `Sol (xhigh)` (57 Eng, `G:25%`) | `Sol (xhigh)` / `Hydrogen (xhigh)` |
| `refator` / `js` | `standard_feature_coder`: refactor local, `web/*.js`, painel, testes | `Hydrogen (high)` (57 Eng, FC 36.3%, 236tps) ou `Sol (high)` (55 Eng, FC 36.7%, CLI) | `Sol (xhigh)` (57 Eng, Slop 10, Transp 78) |
| `visual` | `multimodal_visual_inspector`: PNGs Godot vs Wasm, CSS 3D, palco/tira | `Hydrogen (high)` (57 Eng, multimodal, 236tps) ou `Argon (medium)`* | `Sol (xhigh)` (confere diff/números) |
| `gpu-cor` / `critico` | `systems_critical_coder`: C99/GPU, shader, 3D, glow, parser, runtime | `Sol (xhigh)` (57 Eng, FC 38.5%, Slop 10, 9.0m, CLI; `O:25%` → `Hydrogen high`) | `Hydrogen (xhigh)` (60 Eng, Omni 46) ou `Sol (max)`** |
| `oraculo` / `reflexao` | `deep_oracle_reflect`: `/reflect`, fixture/tolerância Godot, cor/forma | `Hydrogen (xhigh)` (60 Eng, FC 39%, Omni 46, 13m) ou `Sol (max)` (`G:25%`, 59 Eng) | `Hydrogen (xhigh)` (60 Eng, subagente/sessão independente)** |

*\*`Argon (medium)` (`runtime_unbenchmarked`, condicional) só atua como fallback visual/orquestrador com portão verde obrigatório; nunca como juiz cego.*
*\*\*Regra estrita de juiz $\ge$ maker: `Sol (xhigh)` (57 Eng) codifica C99 crítico e `Hydrogen (xhigh)` (60 Eng) ou `Sol (max)` (59 Eng) audita; `Hydrogen (high)` (57 Eng) implementa JS/refactor e `Sol (xhigh)` (57 Eng, Slop 10) julga; em `oraculo` (`Hydrogen xhigh`, 60 Eng), apenas outro `Hydrogen (xhigh)` (60 Eng) atende `juiz >= maker` (`Sol max` 59 Eng entra só se o maker foi `Sol max` 59 Eng ou abaixo).*
</routing_table>

<routing_rules>
1. **Oráculo acima ou igual ao implementador (Anti-Inversão):** quem escreve o oráculo ou audita (`@checker`) roda com Engineering Index $\ge$ do implementador e, sempre que possível, em provedor cruzado (`Hydrogen` ↔ `Sol`). Como `O:25%` derruba `advise.py` para `Sol (medium)` (`52 Eng`), `tools/dispatch.ps1` impede essa inversão comparando contra `-MakerEng` (`High`/`xhigh`/`max`) ou bloqueando para handoff ao `Hydrogen (xhigh)` no Antigravity quando `MakerEng > 59`.
2. **Banimentos e Restrições AA v5.0.1:**
   - **Proibidos:** `Gemini 4 Argon (high)` (`banido`: Slop 65, Transp 15, `28.6m`, `68 tok/s` — empata em `57 Eng` com `Hydrogen high`, porém com `-10.6pp` em FrontierCode `25.7% vs 36.3%`, `3.5x` menos velocidade e `4.8x` mais tempo), `Gemini 3.8 Flash` como juiz (`banido_como_juiz`: Slop 60, Omni 23, `39 Eng`) e família `Anthropic/Claude` (sem acesso). `Gemini 4 Carbon` segue indisponível no `access_profile.json`.
   - **`Gemini 4 Argon (medium)` (`condicional`):** aceito apenas para `multimodal_visual_inspector` ou fallback emergencial de UI quando cotas estiverem críticas; proibido como juiz sem execução de testes.
   - **`GPT-6.1 Terra` (`Omni 28–30 < 35`):** restrito a `standard_feature_coder` e `terminal_automation_agent` em fallback não-estrito; **proibido** em `@checker`, `/compact`, `systems_critical_coder`, `architect_planner` e `deep_oracle_reflect`.
3. **Regra Anti-Loop de Passos (Pareto):** não deixe `Hydrogen (low/medium)` ou `GPT-6.1 Sol (low)` girarem acima de 40–60 passos em tarefas multi-arquivo ambíguas; escale direto para `Hydrogen (high)` ou `Sol (high/xhigh)`, reservando `Hydrogen (xhigh)` (`132k` tokens/tarefa) e `Sol (max)` (`20.1m`) para `deep_oracle_reflect` ou travamentos reais.
4. **Calibração Codex CLI e Limite de Contexto:** no Codex CLI (`>= 0.169.0`), `GPT-6.1 Sol` usa slug `gpt-6.1-sol`; mantenha sessões `< 272K` via `/compact` (`Sol medium`, Slop 10, Org 65, `3.8m`) e anote `rota`, modelo/esforço e rodadas ao fechar cada lote.
</routing_rules>
