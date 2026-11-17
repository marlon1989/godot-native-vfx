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
- **Estado do CLI Gemini e Promoção 6.2:** `gemini` CLI local usa `gemini-api-key` sem chave definida (`rc=41`), portanto `tools/dispatch.ps1` consulta `advise.py --google 0 --json`, promove `sol` para `gpt-6.2-sol` (`500K` ctx, sucessor de `6.1 Sol`), escala `deep_oracle_reflect` em `auto` para `gpt-6.2-astra` (`xhigh`, `272K` ctx) quando o advisor recomenda `Sol >= 55` Eng (`-Agent astra` explícito também assume `xhigh` por padrão), aplica teto `high` em coders `Sol` em `auto`, guarda anti-inversão centralizada no juiz/oráculo e handoff para Antigravity.
- **Execução `Inline-First` (Trava Anti-Burn #1):** Se o lote toca $\le 2$ arquivos com spec fechada (`leitura`, `busca`, `git`, `memoria`, `refator`, `js` simples, ou ajuste pós-BLOCK), o orquestrador Antigravity executa **inline** (aproveitando o KV-Cache quente). Subagente separado (`invoke_subagent` ou `tools/dispatch.ps1`) entra em lotes > 50L, > 2 arquivos, C99 crítico (`Sol xhigh` / `Astra`) ou auditoria cruzada.
- **Checker Estático em 1 Turno (Trava Anti-Burn #2):** O implementador roda o portão CMake e entrega a saída literal vermelha/verde + prova do mutante. O `@checker` audita `git diff` + evidência em **1 único turno Read-Only** (`-s read-only` no Codex ou subagente read-only no Antigravity), sem recompilar C nem rodar loop de mutantes.
- **Teto de 1 Reauditoria (Trava Anti-Burn #3):** Máximo 1 chamada ao `@checker` por lote. Se der `BLOCK` apenas por lacuna de teste, doc ou 1 mutante pontual, corrija inline, prove a morte do mutante no terminal e feche sem reabrir o `@checker`.
</routing_mechanism>

<routing_table>
Todo passo recebe `rota: <nome>`. Base calibrada no catálogo AA v5.0.1 (`pipeline-advisor`, `Anthropic: false`, `Gemini 4 Carbon` indisponível) com promoção explícita para `GPT-6.2 Sol/Astra` (`runtime_unbenchmarked` no AA local, validados em `codex-cli 0.169.0`) e `Orchestrator (Argon)` condicional (`gemini-pro-orchestrator-g1-pro`). Mantém revisão cruzada e **juiz $\ge$ implementador**:

| rota | Papel (`advise.py`) / Quando | maker (inline / UI / CLI) | checker (1 turno estático) |
|---|---|---|---|
| `leitura` / `busca` | `bulk_mechanical_worker`: `/add`, `@scout`, grep ($\le 2$ arq: inline) | `Hydrogen (low)` (36 Eng, 1.3m, 186tps) ou `GPT-6 Luna (low)` (19 Eng, CLI) | nenhum / portão |
| `orquestracao` | `orchestrator_dispatcher`: plano, lotes, despacho (`dispatch.ps1`) | `Hydrogen (high)` (57 Eng, 236tps) ou `Orchestrator (Argon)`* (queda de cota `Hydrogen`) | portão |
| `git` / `cmake` | `terminal_automation_agent`: commit, CMake, ctest | `Hydrogen (high)` (57 Eng, TB 54%) ou `GPT-6.2 Sol (high)` (CLI) | portão |
| `memoria` | `memory_compactor`: `/compact`, `PROJECT_MEMORY.md`, `task.md`, sessão | `GPT-6.2 Sol (medium)` (CLI; piso empírico 6.1 Sol `52 Eng`/`Org 65`) | nenhum |
| `bootstrap` / `contrato` | `architect_planner`: L0/L1, planejar fase, escrever contrato (`C-xx`/`T-xx`) | `Hydrogen (high)` (57 Eng, Omni 44) ou `GPT-6.2 Sol (xhigh)` / `Astra` | `GPT-6.2 Sol (xhigh)` / `Hydrogen (xhigh)` |
| `refator` / `js` | `standard_feature_coder`: refactor local, `web/*.js`, painel, testes | `Hydrogen (high)` (57 Eng, FC 36.3%, 236tps) ou `GPT-6.2 Sol (high)` (CLI) | `GPT-6.2 Sol (xhigh)` / `Astra` |
| `visual` | `multimodal_visual_inspector`: PNGs Godot vs Wasm, CSS 3D, palco/tira | `Hydrogen (high)` (57 Eng, multimodal, 236tps) ou `Argon (medium)`* | `GPT-6.2 Sol (xhigh)` (confere diff/números) |
| `gpu-cor` / `critico` | `systems_critical_coder`: C99/GPU, shader, 3D, glow, parser, runtime | `GPT-6.2 Sol (xhigh)` (CLI; `-Agent astra` em travamentos; `O:25%` → `Hydrogen high`) | `Hydrogen (xhigh)` (60 Eng, Omni 46) ou `GPT-6.2 Astra (xhigh)`** |
| `oraculo` / `reflexao` | `deep_oracle_reflect`: `/reflect`, fixture/tolerância Godot, cor/forma | `Hydrogen (xhigh)` (60 Eng, FC 39%, Omni 46, 13m) ou `GPT-6.2 Astra (xhigh)` (`272K` ctx) | `Hydrogen (xhigh)` (60 Eng, sessão independente)** |

*\*`Orchestrator (Argon)` (`gemini-pro-orchestrator-g1-pro`) e `Argon (medium)` (`runtime_unbenchmarked`, condicionais) compartilham o balde semanal da família Argon (`92%` medido em 2026-11-17, separado do balde `Hydrogen`). `Orchestrator (Argon)` atua só em `orchestrator_dispatcher` quando a cota `Hydrogen` cair (`< 35%`), delegando código/auditoria para `GPT-6.2 Sol/Astra` ou `Hydrogen` com portão verde obrigatório; `Argon (medium)` cobre fallback visual/UI com portão. Nunca atuam como juiz cego.*
*\*\*Regra estrita de juiz $\ge$ maker: até que `GPT-6.2 Astra` receba calibração AA própria, o teto calibrado no Codex permanece `59` (`MakerEng > 59`, como `Hydrogen xhigh` `60 Eng`, exige outro `Hydrogen (xhigh)` em sessão independente no Antigravity). `GPT-6.2 Sol (xhigh)` ou `Astra (xhigh)` auditam makers até `59 Eng` (`Hydrogen high` `57`, `Sol high/xhigh`).*
</routing_table>

<routing_rules>
1. **Oráculo acima ou igual ao implementador (Anti-Inversão):** quem escreve o oráculo ou audita (`@checker`) roda com Engineering Index $\ge$ do implementador e, sempre que possível, em provedor cruzado (`Hydrogen` ↔ `GPT-6.2`). Como `O:25%` derruba `advise.py` para `Sol (medium)` (`52 Eng`), `tools/dispatch.ps1` impede essa inversão comparando contra `-MakerEng` (`High`/`xhigh`/`max`) ou bloqueando para handoff ao `Hydrogen (xhigh)` no Antigravity quando `MakerEng > 59`.
2. **Banimentos e Restrições AA v5.0.1:**
   - **Proibidos:** `Gemini 4 Argon (high)` (`banido`: Slop 65, Transp 15, `28.6m`, `68 tok/s` — empata em `57 Eng` com `Hydrogen high`, porém com `-10.6pp` em FrontierCode `25.7% vs 36.3%`, `3.5x` menos velocidade e `4.8x` mais tempo), `Gemini 3.8 Flash` como juiz (`banido_como_juiz`: Slop 60, Omni 23, `39 Eng`) e família `Anthropic/Claude` (sem acesso). `Gemini 4 Carbon` segue indisponível no `access_profile.json`.
   - **`Orchestrator (Argon)` e `Gemini 4 Argon (medium)` (`condicionais`):** `Orchestrator (Argon)` (`gemini-pro-orchestrator-g1-pro`) fica restrito a `orchestrator_dispatcher` quando a cota `Hydrogen` cair (`< 35%`), aproveitando o balde semanal separado da família Argon sem escrever código crítico direto nem julgar sem portão; `Argon (medium)` só atua como fallback visual/UI com portão verde obrigatório.
   - **`GPT-6.2 Astra` (`272K` ctx, ~6,5× tokens vs `6.2 Sol` no smoke `low`):** reservado a `deep_oracle_reflect`, travamentos reais de C99/GPU ou auditoria de alta complexidade (`-Agent astra`), evitando queima em tarefas diárias cobertas por `GPT-6.2 Sol`.
   - **`GPT-6.1 Terra` (`Omni 28–30 < 35`):** restrito a `standard_feature_coder` e `terminal_automation_agent` em fallback não-estrito; **proibido** em `@checker`, `/compact`, `systems_critical_coder`, `architect_planner` e `deep_oracle_reflect`.
3. **Regra Anti-Loop de Passos (Pareto):** não deixe `Hydrogen (low/medium)` ou `GPT-6.2 Sol (low)` girarem acima de 40–60 passos em tarefas multi-arquivo ambíguas; escale direto para `Hydrogen (high)` ou `GPT-6.2 Sol (high/xhigh)`, reservando `Hydrogen (xhigh)` (`132k` tokens/tarefa) e `GPT-6.2 Astra (xhigh/max)` para `deep_oracle_reflect` ou travamentos reais.
4. **Calibração Codex CLI e Limite de Contexto:** no Codex CLI (`>= 0.169.0`), `GPT-6.2 Sol` usa slug `gpt-6.2-sol` (`500K` ctx) e `GPT-6.2 Astra` usa `gpt-6.2-astra` (`272K` ctx); mantenha sessões `< 272K` via `/compact` (`GPT-6.2 Sol medium`) e anote `rota`, modelo/esforço e rodadas ao fechar cada lote.
</routing_rules>
