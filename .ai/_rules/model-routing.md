---
type: Rule
title: Roteamento de Modelo, Esforço e Anti-Burn por Tarefa
pinned: true
tier: semantic
applies_to: ["*"]
paths: ["task.md", "PLANO_VFX.md", ".ai/**/*"]
enforced_by: none
abstract: "Cada passo leva `rota:`; execução Inline-First (<=2 arquivos), checker Read-Only em 1 turno e Dual-Engine (Gemini 4 Neon/Hydrogen + Orchestrator Argon condicional + Codex GPT-6.2 Sol/Astra)."
summary: "Roteamento Dual-Engine sem Claude Code calibrado em AA v5.0.1 (2026-11-18): Gemini 4 Neon/Hydrogen no Antigravity + Codex CLI (GPT-6.2 Sol/Astra via dispatch.ps1), revisão cruzada real 65–67 Eng e anti-burn."
evidence_count: 18
supporting_sessions: [2026-11-04-03, 2026-11-04-04, 2026-11-07-01, 2026-11-07-04, 2026-11-07-05, 2026-11-07-06, 2026-11-07-07, 2026-11-07-08, 2026-11-10-02, 2026-11-10-04, 2026-11-11-06, 2026-11-11-07, 2026-11-11-08, 2026-11-12-03, 2026-11-12-08, 2026-11-13-01, 2026-11-21-02, 2026-11-21-04]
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
- **Esteira Dual-Engine (Gemini Antigravity + Codex CLI):** Sem acesso ao Claude Code/Anthropic, o projeto opera com **Gemini 4 Neon** (`low/medium/high/xhigh`, AA 2026-11-18) + **Gemini 4 Hydrogen** (`low` `@scout` e fallback rápido) + **Orchestrator (Argon)** / **Argon `medium`** condicionais na UI/subagentes nativos do Antigravity, e com **Codex CLI** (`codex-cli >= 0.169.0`: `gpt-6.2-sol`, `gpt-6.2-astra`, `gpt-6.1-terra`, `gpt-6-luna`) no terminal headless via `tools/dispatch.ps1`.
- **Estado do CLI Gemini e Roteamento AA (2026-11-18):** `gemini` CLI local usa `gemini-api-key` sem chave definida (`rc=41`), portanto `tools/dispatch.ps1` consulta `advise.py --google 0 --json` calibrado em AA v5.0.1 v2.2.0 (`2026-11-18`, com `Gemini 4 Neon` + `GPT-6.2 Sol/Astra` + `Hydrogen`): **`GPT-6.2 Astra`** (`xhigh` `65 Eng`/`49.0% FC`/`48 Omni`/`5.9m`/`33k tok`; `high` `64 Eng`/`4.8m`) lidera código crítico C99/GPU no Codex (3.7× menos tokens Eng que `Neon xhigh`), **`GPT-6.2 Sol`** (`high` `59 Eng`/`Omni 38`/`4.3m`) lidera rotina/terminal/`/compact`, e **`Gemini 4 Neon`** (`medium` `61 Eng`/`51 Omni`/`8.3m`; `high` `65 Eng`/`54 Omni`/`14.8m`; `xhigh` `67 Eng`/`55 Omni`/`21.5m`) assume orquestração (`low`/`medium`), visual/UI (`medium`), e **desbloqueia revisão cruzada real (`65–67 Eng`, `54–55 Omni`) sobre `Astra xhigh/max`**.
- **Execução `Inline-First` (Trava Anti-Burn #1):** Se o lote toca $\le 2$ arquivos com spec fechada (`leitura`, `busca`, `git`, `memoria`, `refator`, `js` simples, ou ajuste pós-BLOCK), o orquestrador Antigravity executa **inline** (aproveitando o KV-Cache quente). Subagente separado (`invoke_subagent` ou `tools/dispatch.ps1`) entra em lotes > 50L, > 2 arquivos, C99 crítico (`Astra xhigh`) ou auditoria cruzada.
- **Checker Estático em 1 Turno (Trava Anti-Burn #2):** O implementador roda o portão CMake e entrega a saída literal vermelha/verde + prova do mutante. O `@checker` audita `git diff` + evidência em **1 único turno Read-Only** (`-s read-only` no Codex ou subagente read-only no Antigravity), sem recompilar C nem rodar loop de mutantes.
- **Teto de 1 Reauditoria (Trava Anti-Burn #3):** Máximo 1 chamada ao `@checker` por lote. Se der `BLOCK` apenas por lacuna de teste, doc ou 1 mutante pontual, corrija inline, prove a morte do mutante no terminal e feche sem reabrir o `@checker`.
</routing_mechanism>

<routing_table>
Todo passo recebe `rota: <nome>`. Calibrado no catálogo AA v5.0.1 v2.2.0 (`2026-11-18`, `pipeline-advisor`, `Anthropic: false`, `Gemini 4 Carbon` indisponível). Mantém revisão cruzada real e **juiz $\ge$ implementador**:

| rota | Papel (`advise.py`) / Quando | maker (inline / UI / CLI) | checker (1 turno estático) |
|---|---|---|---|
| `leitura` / `busca` | `bulk_mechanical_worker`: `/add`, `@scout`, grep ($\le 2$ arq: inline) | `Hydrogen (low)` (36 Eng, 1.5m, 162tps) ou `GPT-6 Luna (low)` (19 Eng, CLI) | nenhum / portão |
| `orquestracao` | `orchestrator_dispatcher`: plano, lotes, despacho (`dispatch.ps1`) | `Neon (low/medium)` (52/61 Eng, 49/51 Omni, 76/77.8% Auto) ou `Orchestrator (Argon)`* | portão |
| `git` / `cmake` | `terminal_automation_agent`: commit, CMake, ctest | `GPT-6.2 Sol (high)` (59 Eng, TB 58.6%, 4.3m) ou `Neon (medium)` (61 Eng, TB 54.5%) | portão |
| `memoria` | `memory_compactor`: `/compact`, `PROJECT_MEMORY.md`, `task.md`, sessão | `GPT-6.2 Sol (high)` (59 Eng, Omni 38, 4.3m, CLI) ou `Neon (low)` (52 Eng, Omni 49, 3.7m) | nenhum |
| `bootstrap` / `contrato` | `architect_planner`: L0/L1, planejar fase, escrever contrato (`C-xx`/`T-xx`) | `GPT-6.2 Astra (xhigh)` (65 Eng, Omni 48, 5.9m) ou `Neon (medium/high)` (61/65 Eng, Omni 51/54) | `Neon (high/xhigh)` / `Astra (high/xhigh)` |
| `refator` / `js` | `standard_feature_coder`: refactor local, `web/*.js`, painel, testes | `GPT-6.2 Sol (high/xhigh)` (59/60 Eng, FC 40.2/42.8%, 4.3/5.1m) ou `Neon (medium)` (61 Eng) | `GPT-6.2 Astra (high)` (64 Eng) / `Neon (high)` (65 Eng) |
| `visual` | `multimodal_visual_inspector`: PNGs Godot vs Wasm, CSS 3D, palco/tira | `Neon (medium)` (61 Eng, Omni 51, multimodal, 8.3m) ou `Hydrogen (high)` (57 Eng, 179tps) | `GPT-6.2 Astra (high)` / `Neon (high)` |
| `gpu-cor` / `critico` | `systems_critical_coder`: C99/GPU, shader, 3D, glow, parser, runtime | `GPT-6.2 Astra (xhigh)` (65 Eng, FC 49.0%, 5.9m, 33k tok; `O:25%` → `Neon medium/high`) | `Neon (high/xhigh)` (65/67 Eng, Omni 54/55) / `Astra (xhigh/max)`** |
| `oraculo` / `reflexao` | `deep_oracle_reflect`: `/reflect`, fixture/tolerância Godot, cor/forma | `GPT-6.2 Astra (xhigh/max)` (65/67 Eng, FC 49.0%) ou `Neon (xhigh)` (67 Eng, Omni 55, 1M ctx) | `Neon (xhigh)` (67 Eng, Omni 55) / `Astra (xhigh/max)`** |

*\*`Orchestrator (Argon)` e `Argon (medium)` compartilham o balde semanal Argon (separado de `Neon`/`Hydrogen`). `Orchestrator (Argon)` atua só em `orchestrator_dispatcher` quando a cota Google cair (`< 35%`); `Argon (medium)` só visual/UI com portão verde. Nunca atuam como juiz cego.*
*\*\*Regra estrita de juiz $\ge$ maker com revisão cruzada real: `Gemini 4 Neon (high/xhigh)` (`65/67 Eng`, `54/55 Omni`) agora iguala ou supera `GPT-6.2 Astra (xhigh/max)` (`65/67 Eng`, `48/50 Omni`) em provedor cruzado — eliminando a antiga limitação do `Hydrogen xhigh` (`60 Eng < 65`). Quando `Neon` implementa (`61/65 Eng`), `Astra (high/xhigh)` (`64/65 Eng`) audita via `dispatch.ps1 -ReadOnly`; quando `Astra (xhigh/max)` implementa (`65/67 Eng`), `Neon (high/xhigh)` (`65/67 Eng`, `54/55 Omni`) audita em provedor cruzado no Antigravity.*
</routing_table>

<routing_rules>
1. **Oráculo acima ou igual ao implementador (Anti-Inversão + Piso `Omni >= 35`):** quem escreve o oráculo, compacta memória ou audita (`@checker`) precisa de `Omni >= 35` e `Engineering Index >=` do implementador (teto `67 Eng` empatado em `Astra max` e `Neon xhigh`, com `Neon xhigh` liderando `Omniscience 55 vs 50`). `tools/dispatch.ps1` bloqueia `GPT-6.2 Sol (low/medium)` (`Omni 25/34 < 35`) nos 5 papéis estritos.
2. **Banimentos, Domínio e Restrições AA v5.0.1 (v2.2.0):**
   - **Proibidos:** `Gemini 4 Argon (high)` (`banido`: Slop 65, Transp 15, `28.6m`), `Gemini 3.8 Flash` como juiz (`banido_como_juiz`: Slop 60, Omni 23, `39 Eng`), `GPT-6.1 Sol` (`obsoleto`) e `Anthropic/Claude` (sem acesso). `Gemini 4 Carbon` segue indisponível (e é dominado por `Neon xhigh`: `67 vs 65 Eng`, `55 vs 54 Omni`, `21.5m vs 24.9m`, `$6.44 vs $7.76`).
   - **Dominados no balde Google:** `Hydrogen (xhigh)` (`60 Eng`, `14.9m`, `132k` tok) é estritamente dominado por `Neon (high)` (`65 Eng`, `54 Omni`, `14.8m`) e até por `Neon (medium)` (`61 Eng`, `51 Omni`, `8.3m`). Reserve `Hydrogen` apenas para `low` (`@scout`, `1.5m`, `162 tok/s`) ou fallback de alta taxa de saída (`179 tok/s`).
   - **`GPT-6.2 Astra` (`272K` ctx, ~`4×` preço vs `Sol`) vs `Gemini 4 Neon` (`1M` ctx, multimodal):** `Astra (xhigh)` continua superior em implementação crítica C99/GPU (`49.0% FC` vs `44.4%`, `5.9m` vs `14.8–21.5m`, `33k` vs `121k` tok Eng); `Neon (medium/high/xhigh)` vence em contexto longo (`1M`), visão/multimodal, `Omniscience` (`51–55`), `AutomationBench` (`77.8–79.3%`) e auditoria/oráculo cruzado.
   - **`GPT-6.2 Sol (low/medium)` e `GPT-6.1 Terra` (`Omni < 35`):** restritos a tarefas não-estritas; **proibidos** nos 5 papéis estritos.
3. **Regra Anti-Loop de Passos & Gatilho `Neon medium → high` (Pareto):** não deixe `Hydrogen (low/medium)` ou `Neon (low)` (`FC 26.9%`) girarem acima de 40–60 passos em tarefas multi-arquivo ambíguas; use `Neon (medium)` (`61 Eng`, `8.3m`) ou `GPT-6.2 Sol (high)` (`59 Eng`, `4.3m`) na rotina JS/UI, **suba `Neon` para `high` (`65 Eng`, `54 Omni`) em tarefas em C e shaders** (ou auditoria cruzada sobre `Astra xhigh`), reservando `Astra (xhigh)` (`65 Eng`, `5.9m`, `33k` tok) para código crítico C99 no Codex e `Neon (xhigh)` para oráculo/auditoria cruzada sobre `Astra max`.
4. **Calibração Codex CLI e Limite de Contexto:** no Codex CLI (`>= 0.169.0`), `GPT-6.2 Sol` usa `gpt-6.2-sol` (`500K` ctx) e `GPT-6.2 Astra` usa `gpt-6.2-astra` (`272K` ctx); mantenha sessões `< 272K` via `/compact` (`GPT-6.2 Sol high` ou `Neon low`) e anote `rota`, modelo/esforço e rodadas ao fechar cada lote.
</routing_rules>
