---
type: Rule
title: Roteamento de Modelo, Esforço e Anti-Burn por Tarefa
pinned: true
tier: semantic
applies_to: ["*"]
paths: ["task.md", "PLANO_VFX.md", ".ai/**/*"]
enforced_by: none
abstract: "Cada passo leva `rota:`; execução Inline-First (<=2 arquivos), checker Read-Only 1 turno e 3 baldes (Antigravity: Neon/Hydrogen/Carbon + Opus 5.5; Codex CLI: GPT-6.2 Astra/Sol)."
summary: "Roteamento Tri-Provedor em 3 baldes (Opção 2 Híbrida): Antigravity (Gemini + Opus 5.5; Argon removido) + Codex CLI (GPT-6.2 Sol/Astra via dispatch.ps1 --google 0 --claude 0), revisão cruzada e anti-burn."
evidence_count: 19
supporting_sessions: [2026-11-04-03, 2026-11-04-04, 2026-11-07-01, 2026-11-07-04, 2026-11-07-05, 2026-11-07-06, 2026-11-07-07, 2026-11-07-08, 2026-11-10-02, 2026-11-10-04, 2026-11-11-06, 2026-11-11-07, 2026-11-11-08, 2026-11-12-03, 2026-11-12-08, 2026-11-13-01, 2026-11-21-02, 2026-11-21-04, 2026-11-21-05]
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
- **Roteamento Automático via `swarm` + `dispatch.ps1` (Opção 2 — Híbrido por Especialidade):** O usuário mantém um padrão leve na UI (`Hydrogen medium`/`Neon medium` ou `Opus 5.5 medium` se Gemini zerar e Claude tiver cota). No início de cada sessão/lote, o coordenador consulta `swarm(action="models", all=true)` para ler as **cotas vivas e horários de reset** dos baldes do Antigravity: `swarm` nativo só enxerga modelos do Antigravity (Gemini/Claude), enquanto **Codex CLI (`tools/dispatch.ps1`)** roda os modelos OpenAI (`GPT-6.2 Sol`/`Astra`). Na **Opção 2**, código/auditoria pesada vão para `tools/dispatch.ps1` e o Antigravity (`/swarm` ou inline) fica para coordenação leve e inspeção visual (`Neon medium`). `swarm(action="model")` funciona somente com swarm já ativo (`[measured]`); em chat avulso, o coordenador alerta em 1 linha apenas quando o balde atual cruzar `< 15%`.
- **Esteira em 3 Baldes (`Argon` removido do Antigravity):** (1) **Gemini Models** (`gemini-4-neon-{low,medium,high,xhigh}`, `gemini-4-hydrogen-{low..xhigh}`, `gemini-4-carbon-*` — atenção: `Orchestrator (Gemini 4 Neon High)` consome o mesmo balde Gemini), (2) **Claude & GPT no Antigravity** (`claude-opus-5-5-{medium,high}` apenas — confirmado via `swarm(models)` que `xhigh`/`max` não existem na UI), e (3) **Codex CLI (OpenAI)** (`codex-cli >= 0.169.0`: `gpt-6.2-sol`, `gpt-6.2-astra`, `gpt-6.1-terra`, `gpt-6-luna`) via `tools/dispatch.ps1`.
- **Estado do CLI e Roteamento AA:** `tools/dispatch.ps1` consulta `advise.py --google 0 --claude 0 --json`: **`GPT-6.2 Astra`** (`xhigh` `65 Eng`/`49.0% FC`/`48 Omni`/`5.9m`/`33k tok`; `high` `64 Eng`) lidera C99/GPU e `@checker` no Codex; **`GPT-6.2 Sol`** (`high` `59 Eng`/`Omni 38`/`4.3m`; `xhigh` `60 Eng`) lidera rotina/terminal/`/compact`; **`Gemini 4 Neon`** (`low`/`medium` `52/61 Eng`, `76.0/77.8% Auto`; `high` `65 Eng`/`54 Omni`; `xhigh` `67 Eng`/`55 Omni`) lidera orquestração verde, multimodal (`visual`) e revisão cruzada `>= 64 Eng`; **`Claude Opus 5.5` (`medium`/`high`: `54/58 Eng`, `40/42 Omni`)** atua como válvula de alívio para orquestração+inline/`/compact` quando Gemini $< 35\%$ e Claude $\ge 15\%$.
- **Execução `Inline-First` (Trava Anti-Burn #1):** Se o lote toca $\le 2$ arquivos com spec fechada (`leitura`, `busca`, `git`, `memoria`, `refator`, `js` simples, ou ajuste pós-BLOCK), o coordenador (`Neon`, `Hydrogen` ou `Opus 5.5`) executa **inline**. Subagente separado (`invoke_subagent`, `swarm(add)` para visual ou `tools/dispatch.ps1` para código/auditoria) entra em lotes > 50L, > 2 arquivos, C99 crítico (`Astra xhigh`) ou auditoria cruzada.
- **Checker Estático em 1 Turno (Trava Anti-Burn #2):** O implementador roda o portão CMake e entrega a saída literal vermelha/verde + prova do mutante. O `@checker` audita `git diff` + evidência em **1 único turno Read-Only**, sem recompilar C nem rodar loop de mutantes.
- **Teto de 1 Reauditoria (Trava Anti-Burn #3):** Máximo 1 chamada ao `@checker` por lote. Se der `BLOCK` apenas por lacuna de teste, doc ou 1 mutante pontual, corrija inline, prove a morte do mutante no terminal e feche sem reabrir o `@checker`.
- **EGM Cirúrgico (Trava Anti-Burn #4):** Proibido disparar o trio `egm-design` + `egm-implementation-readiness` + `egm-codebase-details` em paralelo ou `egm-review-loop` multi-rodada por padrão (medição 2026-12-01: `54,2%` dos steps em 7d, `50%` do `Neon high` e `84%` do `Opus 5.5` em 48h). Use no máximo `1` revisor conforme o artefato (`egm-implementation-readiness` para plano ou `egm-codebase-details` para código), em passagem única e `GoldfishContext` mínimo.
- **Anti-Drift `High`/`xhigh` & Herança de Subagentes (Trava Anti-Burn #5):** Nunca manter `Hydrogen (high/xhigh)` ou `Neon (high/xhigh)` fixos em sessões longas (acionar `/compact` ao passar de `~200` linhas). Ao invocar subagentes de leitura/EGM/checagem textual via `invoke_subagent` com o pai em `high`/`Opus`, passe `Model: "flash"` em vez de `inherit`, reservando `inherit`/`pro` apenas para o `@checker` estático de código crítico.
</routing_mechanism>

<orchestrator_selector>
Regra de **Despacho Automático (`swarm(action="add", model="<id>")` / `swarm(action="model")` em swarm ativo)** conforme cota viva lida em `swarm(action="models", all=true)`:

| Cota / Fase da Tarefa | ID no `swarm` (`add` / `model`) | Balde Consumido | Quando usar / Limite rígido |
|---|---|---|---|
| **Gemini $\ge 35\%$, despacho puro p/ Codex** | `gemini-4-neon-low` | Gemini Models | `76.0% Auto`, `49 Omni`, `3.7m` (`$0.75`). Melhor Pareto quando Codex faz o código. |
| **Gemini $\ge 35\%$, rotina / inline JS / visual** | `gemini-4-neon-medium` | Gemini Models | `77.8% Auto`, `61 Eng`, `51 Omni`, `8.3m`. Padrão diário híbrido. |
| **C99 / Shaders inline ou auditoria `Astra xhigh`** | `gemini-4-neon-high` | Gemini Models | `79.2% Auto`, `65 Eng`, `54 Omni`, `14.8m`. Gatilho pontual; voltar p/ `medium` após fechar. |
| **Oráculo profundo / auditoria `Astra max`** | `gemini-4-neon-xhigh` | Gemini Models | `67 Eng`, `55 Omni`, `21.5m`. **Nunca deixar fixo** (queima `3.4×` sobre `medium`). |
| **Gemini $< 35\%$, despacho puro p/ Codex (Claude esgotado)** | `gemini-4-hydrogen-medium` / `gemini-4-neon-low` | Gemini Models (baixo custo) | Despacha `maker`/`checker` no **Codex CLI** (`tools/dispatch.ps1`) e lê só resumos finais; evitar `Orchestrator (Gemini 4 Neon High)` que consome `high` no mesmo balde. |
| **Gemini $< 35\%$, com inline / plano / `/compact`** | `claude-opus-5-5-medium` (ou `high` se Claude $\ge 35\%$) | **Claude/GPT (separado)** | `54/58 Eng`, `40/42 Omni`, sem Slop extremo. Preserva Gemini para visual (`Neon medium`) e auditoria cruzada (`Neon high`). Teto `58 Eng` (`xhigh`/`max` indisponíveis). |
| **Proibidos no auto-chaveamento** | `claude-opus-5-5-low`, `claude-sonnet-5-5-*`, `gemini-3.8-flash-*` (juiz) | — | `Opus low` (`15.8% FC`), `Sonnet 5.5` (`Omni <= 30 < 35`), `3.8 Flash` (`Omni 23`). |
</orchestrator_selector>

<routing_table>
Todo passo recebe `rota: <nome>`. Calibrado no catálogo AA v5.0.1 (`pipeline-advisor`, 3 baldes: Gemini, Claude/GPT e Codex CLI). Mantém revisão cruzada real e **juiz $\ge$ implementador**:

| rota | Papel (`advise.py`) / Quando | maker (inline / UI / CLI) | checker (1 turno estático) |
|---|---|---|---|
| `leitura` / `busca` | `bulk_mechanical_worker`: `/add`, `@scout`, grep ($\le 2$ arq: inline) | `Hydrogen (low)` (36 Eng, 1.5m, 162tps) ou `GPT-6 Luna (low)` (19 Eng, CLI) | nenhum / portão |
| `orquestracao` | `orchestrator_dispatcher`: plano, lotes, despacho (`dispatch.ps1`) | `Neon (low/medium)` (`G>=35%`) \| `Opus 5.5 (medium/high)` (`C>=15%`) \| `Hydrogen (medium)`/`Neon (low)` (`G<35%`, despacho p/ Codex) | portão |
| `git` / `cmake` | `terminal_automation_agent`: commit, CMake, ctest | `GPT-6.2 Sol (high)` (59 Eng, TB 58.6%, 4.3m) \| `Neon (medium)` \| `Opus 5.5 (medium)` (`G<35%`) | portão |
| `memoria` | `memory_compactor`: `/compact`, `PROJECT_MEMORY.md`, `task.md`, sessão | `GPT-6.2 Sol (high)` (59 Eng, Omni 38, CLI) \| `Neon (low)` (52 Eng, Omni 49) \| `Opus 5.5 (medium/high)` (`G<35%`) | nenhum |
| `bootstrap` / `contrato` | `architect_planner`: L0/L1, planejar fase, escrever contrato (`C-xx`/`T-xx`) | `GPT-6.2 Astra (xhigh)` (65 Eng, 5.9m) \| `Neon (medium/high)` \| `Opus 5.5 (high)` (`G<35%`, 58 Eng) | `Neon (high/xhigh)` \| `Astra (high/xhigh)` |
| `refator` / `js` | `standard_feature_coder`: refactor local, `web/*.js`, painel, testes | `GPT-6.2 Sol (high/xhigh)` (59/60 Eng, 4.3/5.1m) \| `Neon (medium)` (61 Eng) \| `Opus 5.5 (high)` (`G<35%`, 58 Eng) | `Astra (high)` (64) \| `Neon (high)` (65) |
| `visual` | `multimodal_visual_inspector`: PNGs Godot vs Wasm, CSS 3D, palco/tira | `Neon (medium)` (61 Eng, Omni 51, multimodal, 8.3m) | `Astra (high)` \| `Neon (high)` |
| `gpu-cor` / `critico` | `systems_critical_coder`: C99/GPU, shader, 3D, glow, parser, runtime | `GPT-6.2 Astra (xhigh)` (65 Eng, FC 49.0%, 5.9m, 33k tok) \| `Neon (high)` (C/shaders, 65 Eng) | `Neon (high/xhigh)` (65/67) \| `Astra (xhigh/max)` (65/67)* |
| `oraculo` / `reflexao` | `deep_oracle_reflect`: `/reflect`, fixture/tolerância Godot, cor/forma | `GPT-6.2 Astra (xhigh/max)` (65/67 Eng) \| `Neon (xhigh)` (67 Eng, Omni 55, 1M) | `Neon (xhigh)` (67) \| `Astra (xhigh/max)` (65/67)* |

*\*Regra estrita de juiz $\ge$ maker: como o Antigravity expõe `Opus 5.5` apenas até `high` (`58 Eng`, sem `xhigh`/`max`), a auditoria cruzada `>= 59 Eng` (`Sol high`, `Neon medium/high`, `Astra xhigh/max`) permanece entre **`GPT-6.2 Astra (high/xhigh/max)`** e **`Gemini 4 Neon (high/xhigh)`** — ou `Astra` (`-ReadOnly`) no Codex CLI quando o balde Gemini estiver `< 35%`, preservando os últimos `%` do Gemini exclusivamente para visual (`Neon medium`).*
</routing_table>

<routing_rules>
1. **Oráculo acima ou igual ao implementador (Anti-Inversão + Piso `Omni >= 35`):** quem escreve o oráculo, compacta memória ou audita (`@checker`) precisa de `Omni >= 35` e `Engineering Index >=` do implementador (teto `67 Eng` em `Astra max`/`Neon xhigh`; `Opus 5.5 high` tem teto `58 Eng`, logo não audita `Sol high 59` nem `Astra`/`Neon`). `tools/dispatch.ps1` bloqueia `GPT-6.2 Sol (low/medium)` (`Omni 25/34 < 35`) nos 5 papéis estritos.
2. **Banimentos, Domínio e Restrições AA v5.0.1:**
   - **Proibidos:** `Gemini 3.8 Flash` juiz (`Slop 60`, `Omni 23`), `Claude Sonnet 5.5` (`Omni 19–30 < 35`), `Claude Opus 5.5 (low)` (`43 Eng`, `15.8% FC`), `GPT-6.1 Sol` (`obsoleto`). `Opus 5.5 (xhigh/max)` não existem na UI do Antigravity, e `Argon` foi removido da UI.
   - **Dominados no balde Google:** `Hydrogen (high/xhigh)` consome o mesmo balde Gemini de `Neon` (`620` steps `high` em 7d) e é dominado por `Neon (medium/high)`. Use `Hydrogen (low/medium)` para `@scout` ou despacho leve para Codex CLI quando `Gemini < 35%`.
   - **Equilíbrio Automático dos 3 Baldes (Opção 2):** `Astra (xhigh)` / `Sol (high/xhigh)` no Codex CLI (`tools/dispatch.ps1`) absorvem implementação C99/GPU/JS, testes e `@checker -ReadOnly`; `Neon (medium)` no Antigravity fica para inspeção visual (`visual`); `Opus 5.5 (medium/high)` absorve orquestração+inline/`/compact` quando Gemini $< 35\%$ e Claude tiver cota.
   - **`GPT-6.2 Sol (low/medium)` e `GPT-6.1 Terra` (`Omni < 35`):** restritos a tarefas não-estritas; **proibidos** nos 5 papéis estritos.
3. **Regra Anti-Loop de Passos & Auto-Chaveamento (Pareto):** nunca deixe o coordenador fixo em `gemini-4-neon-xhigh` nem `Orchestrator (Gemini 4 Neon High)`; use `swarm(action="models", all=true)` para checar cotas vivas e reserve `gemini-4-neon-high` só para **C/shaders ou auditoria cruzada**, voltando a `medium`/`low` (ou chaveando para `claude-opus-5-5-medium` / `tools/dispatch.ps1` quando `Gemini < 35%`).
4. **Calibração Codex CLI e Limite de Contexto:** no Codex CLI (`>= 0.169.0`), `tools/dispatch.ps1` roda `advise.py --google 0 --claude 0 --json`, mantendo `gpt-6.2-sol` (`500K`) e `gpt-6.2-astra` (`272K`); mantenha sessões `< 272K` via `/compact` e anote `rota`, modelo/esforço e rodadas ao fechar cada lote.
</routing_rules>
