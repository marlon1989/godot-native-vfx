---
type: Rule
title: Roteamento de Modelo, Esforço e Anti-Burn por Tarefa
pinned: true
tier: semantic
applies_to: ["*"]
paths: ["task.md", "PLANO_VFX.md", ".ai/**/*"]
enforced_by: none
abstract: "Cada passo leva `rota:`; execução Inline-First (<=2 arquivos), checker Read-Only em 1 turno e Dual-Engine (Gemini 4 Hydrogen + Orchestrator Argon condicional + Codex GPT-6.2 Sol/Astra)."
summary: "Roteamento Dual-Engine sem Claude Code: Gemini 4 Hydrogen + Orchestrator (Argon) condicional no Antigravity + Codex CLI (tools/dispatch.ps1 com GPT-6.2 Sol/Astra), revisão cruzada e anti-burn."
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
- **Esteira Dual-Engine (Gemini Antigravity + Codex CLI):** Sem acesso ao Claude Code/Anthropic, o projeto opera com **Gemini 4 Hydrogen** (e **Orchestrator (Argon)** / **Gemini 4 Argon `medium`** condicionais) na UI, execução inline e subagentes nativos do Antigravity (`invoke_subagent` / `swarm`), e com **Codex CLI** (`codex-cli >= 0.169.0`: `gpt-6.2-sol`, `gpt-6.2-astra`, `gpt-6.1-terra`, `gpt-6-luna`) no terminal headless via `tools/dispatch.ps1`.
- **Estado do CLI Gemini e Roteamento AA (2026-11-17):** `gemini` CLI local usa `gemini-api-key` sem chave definida (`rc=41`), portanto `tools/dispatch.ps1` consulta `advise.py --google 0 --json` já calibrado com o catálogo AA v5.0.1 de 2026-11-17 (`GPT-6.2 Sol/Astra` + `Gemini 4 Hydrogen`): usa **`GPT-6.2 Astra`** (`xhigh` `65 Eng`/`49.0% FC`/`48 Omni`/`5.9m`; `high` `64 Eng`/`4.8m`; `medium` `60 Eng`/`3.7m`) em papéis críticos/arquitetura/auditoria/oráculo, **`GPT-6.2 Sol`** (`high` `59 Eng`/`Omni 38`/`4.3m`) em features/terminal/`/compact`, aplica teto `high` em coders `Sol` de rotina, bloqueia `Sol low/medium` (`Omni 25/34 < 35`) de papéis estritos e faz guarda anti-inversão centralizada (`teto 67 Eng`).
- **Execução `Inline-First` (Trava Anti-Burn #1):** Se o lote toca $\le 2$ arquivos com spec fechada (`leitura`, `busca`, `git`, `memoria`, `refator`, `js` simples, ou ajuste pós-BLOCK), o orquestrador Antigravity executa **inline** (aproveitando o KV-Cache quente). Subagente separado (`invoke_subagent` ou `tools/dispatch.ps1`) entra em lotes > 50L, > 2 arquivos, C99 crítico (`Astra xhigh` / `Sol xhigh`) ou auditoria cruzada.
- **Checker Estático em 1 Turno (Trava Anti-Burn #2):** O implementador roda o portão CMake e entrega a saída literal vermelha/verde + prova do mutante. O `@checker` audita `git diff` + evidência em **1 único turno Read-Only** (`-s read-only` no Codex ou subagente read-only no Antigravity), sem recompilar C nem rodar loop de mutantes.
- **Teto de 1 Reauditoria (Trava Anti-Burn #3):** Máximo 1 chamada ao `@checker` por lote. Se der `BLOCK` apenas por lacuna de teste, doc ou 1 mutante pontual, corrija inline, prove a morte do mutante no terminal e feche sem reabrir o `@checker`.
</routing_mechanism>

<routing_table>
Todo passo recebe `rota: <nome>`. Calibrado no catálogo AA v5.0.1 (`2026-11-17`, `pipeline-advisor`, `Anthropic: false`, `Gemini 4 Carbon` indisponível) + `Orchestrator (Argon)` condicional (`gemini-pro-orchestrator-g1-pro`). Mantém revisão cruzada e **juiz $\ge$ implementador**:

| rota | Papel (`advise.py`) / Quando | maker (inline / UI / CLI) | checker (1 turno estático) |
|---|---|---|---|
| `leitura` / `busca` | `bulk_mechanical_worker`: `/add`, `@scout`, grep ($\le 2$ arq: inline) | `Hydrogen (low)` (36 Eng, 1.5m, 162tps) ou `GPT-6 Luna (low)` (19 Eng, CLI) | nenhum / portão |
| `orquestracao` | `orchestrator_dispatcher`: plano, lotes, despacho (`dispatch.ps1`) | `Hydrogen (high/medium)` (57/49 Eng, 179/166tps) ou `Orchestrator (Argon)`* (queda `Hydrogen`) | portão |
| `git` / `cmake` | `terminal_automation_agent`: commit, CMake, ctest | `Hydrogen (high)` (57 Eng, TB 54%) ou `GPT-6.2 Sol (high)` (59 Eng, TB 58.6%, 4.3m) | portão |
| `memoria` | `memory_compactor`: `/compact`, `PROJECT_MEMORY.md`, `task.md`, sessão | `GPT-6.2 Sol (high)` (59 Eng, Omni 38, 4.3m, CLI) ou `Astra (medium)` (60 Eng, Omni 45, 3.7m) | nenhum |
| `bootstrap` / `contrato` | `architect_planner`: L0/L1, planejar fase, escrever contrato (`C-xx`/`T-xx`) | `Hydrogen (high)` (57 Eng, Omni 44) ou `GPT-6.2 Astra (xhigh)` (65 Eng, Omni 48, 5.9m) | `GPT-6.2 Astra (high/xhigh)` / `Hydrogen (xhigh)` |
| `refator` / `js` | `standard_feature_coder`: refactor local, `web/*.js`, painel, testes | `Hydrogen (high)` (57 Eng, FC 36.3%, 179tps) ou `GPT-6.2 Sol (high)` (59 Eng, FC 40.2%, 4.3m) | `GPT-6.2 Astra (high)` (64 Eng) / `Sol (xhigh)` (60 Eng) |
| `visual` | `multimodal_visual_inspector`: PNGs Godot vs Wasm, CSS 3D, palco/tira | `Hydrogen (high)` (57 Eng, multimodal, 179tps) ou `Argon (medium)`* | `GPT-6.2 Astra (high)` / `Sol (xhigh)` |
| `gpu-cor` / `critico` | `systems_critical_coder`: C99/GPU, shader, 3D, glow, parser, runtime | `GPT-6.2 Astra (xhigh)` (65 Eng, FC 49.0%, 5.9m; `O:25%` → `Astra medium` 60 Eng) ou `Sol (xhigh)` | `Hydrogen (xhigh)` (60 Eng) / `Astra (xhigh/max)`** |
| `oraculo` / `reflexao` | `deep_oracle_reflect`: `/reflect`, fixture/tolerância Godot, cor/forma | `GPT-6.2 Astra (xhigh/max)` (65/67 Eng, FC 49.0%, Omni 48/50, 5.9/10.4m) | `Astra (xhigh/max)` / `Hydrogen (xhigh)`** |

*\*`Orchestrator (Argon)` (`gemini-pro-orchestrator-g1-pro`) e `Argon (medium)` (`runtime_unbenchmarked`, condicionais) compartilham o balde semanal da família Argon (`92%` medido em 2026-11-17, separado do balde `Hydrogen`). `Orchestrator (Argon)` atua só em `orchestrator_dispatcher` quando a cota `Hydrogen` cair (`< 35%`), delegando código/auditoria para `GPT-6.2 Sol/Astra` ou `Hydrogen` com portão verde obrigatório; `Argon (medium)` cobre fallback visual/UI com portão. Nunca atuam como juiz cego.*
*\*\*Regra estrita de juiz $\ge$ maker: `GPT-6.2 Astra (high/xhigh/max)` (`64/65/67 Eng`, `Omni 47/48/50`) e `GPT-6.2 Sol (xhigh/max)` (`60/61 Eng`, `Omni 39/40`) superam ou empatam com `Hydrogen (xhigh)` (`60 Eng`). Se `Astra (xhigh)` (`65 Eng`) implementa C99 crítico, o juiz usa `Astra (xhigh/max)` (`65/67 Eng`) em sessão independente ou `Hydrogen (xhigh)` apenas quando `MakerEng <= 60` (`Sol xhigh`, `Hydrogen high/xhigh`, `Astra medium`).*
</routing_table>

<routing_rules>
1. **Oráculo acima ou igual ao implementador (Anti-Inversão + Piso `Omni >= 35`):** quem escreve o oráculo, compacta memória ou audita (`@checker`) precisa de `Omni >= 35` e `Engineering Index >=` do implementador (teto Codex `67 Eng` em `Astra max`). `tools/dispatch.ps1` bloqueia `GPT-6.2 Sol (low/medium)` (`Omni 25/34 < 35`) em **todos** os 5 papéis estritos (incluindo `/compact`) e promove `O:25%` (`Astra medium` `60 Eng`) ou falha antes de gerar inversão.
2. **Banimentos e Restrições AA v5.0.1:**
   - **Proibidos:** `Gemini 4 Argon (high)` (`banido`: Slop 65, Transp 15, `28.6m`, `68 tok/s`), `Gemini 3.8 Flash` como juiz (`banido_como_juiz`: Slop 60, Omni 23, `39 Eng`), `GPT-6.1 Sol` (`obsoleto`, substituído por `6.2 Sol/Astra`) e família `Anthropic/Claude` (sem acesso). `Gemini 4 Carbon` segue indisponível.
   - **`Orchestrator (Argon)` e `Gemini 4 Argon (medium)` (`condicionais`):** `Orchestrator (Argon)` fica restrito a `orchestrator_dispatcher` quando a cota `Hydrogen` cair (`< 35%`); `Argon (medium)` só atua como fallback visual/UI com portão verde obrigatório.
   - **`GPT-6.2 Sol (low/medium)` (`Omni 25/34 < 35`):** restritos a tarefas não-estritas (`bulk_mechanical_worker`, `standard_feature_coder` em `O:25%`, `terminal_automation_agent`); **proibidos** em `@checker`, `/compact`, `systems_critical_coder`, `architect_planner` e `deep_oracle_reflect`.
   - **`GPT-6.2 Astra` (`272K` ctx no Codex Plus, ~`4×` preço/cota por token vs `Sol` e `16k` no smoke trivial `low`):** reservado a `systems_critical_coder`, `architect_planner`, `gate_judge_auditor` e `deep_oracle_reflect`; tarefas diárias de feature/terminal/`/compact` ficam em `GPT-6.2 Sol (high)` (`59 Eng, Omni 38, $0.56, 4.3m`).
   - **`GPT-6.1 Terra` (`Omni 28–30 < 35`):** restrito a fallback não-estrito; **proibido** nos 5 papéis estritos.
3. **Regra Anti-Loop de Passos (Pareto):** não deixe `Hydrogen (low/medium)` ou `GPT-6.2 Sol (low)` girarem acima de 40–60 passos em tarefas multi-arquivo ambíguas; escale para `Hydrogen (high)` ou `GPT-6.2 Sol (high)` (`59 Eng, 4.3m`), reservando `Astra (xhigh)` (`65 Eng, 5.9m`, `~33k` tokens Eng vs `132k` do `Hydrogen xhigh`) para código crítico/oráculo.
4. **Calibração Codex CLI e Limite de Contexto:** no Codex CLI (`>= 0.169.0`), `GPT-6.2 Sol` usa `gpt-6.2-sol` (`500K` ctx) e `GPT-6.2 Astra` usa `gpt-6.2-astra` (`272K` ctx); mantenha sessões `< 272K` via `/compact` (`GPT-6.2 Sol high` `59 Eng / Omni 38`) e anote `rota`, modelo/esforço e rodadas ao fechar cada lote.
</routing_rules>
