---
type: Rule
title: Roteamento de Modelo, Esforço e Anti-Burn por Tarefa
pinned: true
tier: semantic
applies_to: ["*"]
paths: ["task.md", "PLANO_VFX.md", ".ai/**/*"]
enforced_by: none
abstract: "Cada passo leva `rota:`; execução Inline-First (<=2 arquivos), checker Read-Only 1 turno e 4 baldes (Antigravity: Neon/Hydrogen, Argon, Opus 5.5 + Codex CLI: GPT-6.2 Astra/Sol)."
summary: "Roteamento Tri-Provedor em 4 baldes calibrado em AA v5.0.1 (2026-11-21): Antigravity Orchestrator configurável (Neon / Argon medium / Opus 5.5) + Codex CLI (GPT-6.2 Sol/Astra via dispatch.ps1 --google 0 --claude 0), revisão cruzada tri-provedor e anti-burn."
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
- **Roteamento Automático via `swarm` + `dispatch.ps1` (Zero Confusão na UI):** O usuário mantém um único padrão simples na UI (`Neon medium` em dia normal, ou `Argon`/`Opus 5.5 medium` se Gemini zerar) e não precisa trocar de modelo por tarefa. No início de cada sessão/lote, o coordenador consulta `swarm(action="models", all=true)` para ler as **cotas vivas e horários de reset** dos 3 baldes do Antigravity e despacha cada worker no modelo exato via `swarm(action="add", model="<id>")` ou via `tools/dispatch.ps1` (Codex CLI). `swarm(action="model")` funciona somente com swarm já ativo (`[measured]`); em chat avulso, o coordenador alerta em 1 linha apenas quando o balde atual cruzar `< 15%`.
- **Esteira em 4 Baldes (Antigravity + Codex CLI):** (1) **Gemini Models** (`gemini-4-neon-{low,medium,high,xhigh}` + `gemini-4-hydrogen-{low..xhigh}`), (2) **Gemini 4 Argon** (`gemini-pro-orchestrator-g1-pro` / `gemini-4-argon-medium`, balde semanal próprio), (3) **Claude & GPT no Antigravity** (`claude-opus-5-5-{medium,high}` apenas — confirmado via `swarm(models)` que `xhigh`/`max` não existem na UI), e (4) **Codex CLI** (`codex-cli >= 0.169.0`: `gpt-6.2-sol`, `gpt-6.2-astra`, `gpt-6.1-terra`, `gpt-6-luna`) via `tools/dispatch.ps1`.
- **Estado do CLI e Roteamento AA (2026-11-21):** `tools/dispatch.ps1` consulta `advise.py --google 0 --claude 0 --json`: **`GPT-6.2 Astra`** (`xhigh` `65 Eng`/`49.0% FC`/`48 Omni`/`5.9m`/`33k tok`; `high` `64 Eng`) lidera C99/GPU no Codex; **`GPT-6.2 Sol`** (`high` `59 Eng`/`Omni 38`/`4.3m`) lidera rotina/terminal/`/compact`; **`Gemini 4 Neon`** (`low`/`medium` `52/61 Eng`, `76.0/77.8% Auto`; `high` `65 Eng`/`54 Omni`; `xhigh` `67 Eng`/`55 Omni`) lidera orquestração verde, multimodal e revisão cruzada `>= 64 Eng`; **`Claude Opus 5.5` (`medium`/`high`: `54/58 Eng`, `40/42 Omni`)** atua como válvula de alívio segura para orquestração+inline/`/compact` quando Gemini $< 35\%$ (sem queimar Gemini para visual/auditoria); **`Orchestrator (Argon)` (`gemini-pro-orchestrator-g1-pro`)** atua como válvula de despacho puro para Codex com balde 100% isolado.
- **Execução `Inline-First` (Trava Anti-Burn #1):** Se o lote toca $\le 2$ arquivos com spec fechada (`leitura`, `busca`, `git`, `memoria`, `refator`, `js` simples, ou ajuste pós-BLOCK), o coordenador (`Neon` ou `Opus 5.5`, **nunca `Argon`**) executa **inline**. Subagente separado (`invoke_subagent`, `swarm(add)` ou `tools/dispatch.ps1`) entra em lotes > 50L, > 2 arquivos, C99 crítico (`Astra xhigh`) ou auditoria cruzada.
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
| **Gemini $< 35\%$, despacho puro p/ Codex** | `gemini-pro-orchestrator-g1-pro` | **Argon (separado)** | `Orchestrator (Argon)`: `~77.5% Auto`, zero queima em Gemini/Claude. **SÓ despacho p/ Codex**; proibido inline-code, juiz e `Argon high`. |
| **Gemini $< 35\%$, com inline / plano / `/compact`** | `claude-opus-5-5-medium` (ou `high` se Claude $\ge 35\%$) | **Claude/GPT (separado)** | `54/58 Eng`, `40/42 Omni`, sem Slop extremo. Preserva Gemini para visual (`Neon medium`) e auditoria cruzada (`Neon high`). Teto `58 Eng` (`xhigh`/`max` indisponíveis). |
| **Proibidos no auto-chaveamento** | `gemini-4-argon-high`, `claude-opus-5-5-low`, `claude-sonnet-5-5-*`, `gemini-3.8-flash-*` (juiz) | — | `Argon high` (`Slop 65`), `Opus low` (`15.8% FC`), `Sonnet 5.5` (`Omni <= 30 < 35`), `3.8 Flash` (`Omni 23`). |
</orchestrator_selector>

<routing_table>
Todo passo recebe `rota: <nome>`. Calibrado no catálogo AA v5.0.1 v2.2.0 (`2026-11-21`, `pipeline-advisor`, 4 baldes verificados em `swarm(models)`). Mantém revisão cruzada real e **juiz $\ge$ implementador**:

| rota | Papel (`advise.py`) / Quando | maker (inline / UI / CLI) | checker (1 turno estático) |
|---|---|---|---|
| `leitura` / `busca` | `bulk_mechanical_worker`: `/add`, `@scout`, grep ($\le 2$ arq: inline) | `Hydrogen (low)` (36 Eng, 1.5m, 162tps) ou `GPT-6 Luna (low)` (19 Eng, CLI) | nenhum / portão |
| `orquestracao` | `orchestrator_dispatcher`: plano, lotes, despacho (`dispatch.ps1`) | `Neon (low/medium)` (`G>=35%`) \| `Orchestrator (Argon)` (`G<35%`, despacho puro)* \| `Opus 5.5 (medium/high)` (`G<35%`, inline) | portão |
| `git` / `cmake` | `terminal_automation_agent`: commit, CMake, ctest | `GPT-6.2 Sol (high)` (59 Eng, TB 58.6%, 4.3m) \| `Neon (medium)` \| `Opus 5.5 (medium)` (`G<35%`) | portão |
| `memoria` | `memory_compactor`: `/compact`, `PROJECT_MEMORY.md`, `task.md`, sessão | `GPT-6.2 Sol (high)` (59 Eng, Omni 38, CLI) \| `Neon (low)` (52 Eng, Omni 49) \| `Opus 5.5 (medium/high)` (`G<35%`) | nenhum |
| `bootstrap` / `contrato` | `architect_planner`: L0/L1, planejar fase, escrever contrato (`C-xx`/`T-xx`) | `GPT-6.2 Astra (xhigh)` (65 Eng, 5.9m) \| `Neon (medium/high)` \| `Opus 5.5 (high)` (`G<35%`, 58 Eng) | `Neon (high/xhigh)` \| `Astra (high/xhigh)` |
| `refator` / `js` | `standard_feature_coder`: refactor local, `web/*.js`, painel, testes | `GPT-6.2 Sol (high/xhigh)` (59/60 Eng, 4.3/5.1m) \| `Neon (medium)` (61 Eng) \| `Opus 5.5 (high)` (`G<35%`, 58 Eng) | `Astra (high)` (64) \| `Neon (high)` (65) |
| `visual` | `multimodal_visual_inspector`: PNGs Godot vs Wasm, CSS 3D, palco/tira | `Neon (medium)` (61 Eng, Omni 51, multimodal, 8.3m) | `Astra (high)` \| `Neon (high)` |
| `gpu-cor` / `critico` | `systems_critical_coder`: C99/GPU, shader, 3D, glow, parser, runtime | `GPT-6.2 Astra (xhigh)` (65 Eng, FC 49.0%, 5.9m, 33k tok) \| `Neon (high)` (C/shaders, 65 Eng) | `Neon (high/xhigh)` (65/67) \| `Astra (xhigh/max)` (65/67)** |
| `oraculo` / `reflexao` | `deep_oracle_reflect`: `/reflect`, fixture/tolerância Godot, cor/forma | `GPT-6.2 Astra (xhigh/max)` (65/67 Eng) \| `Neon (xhigh)` (67 Eng, Omni 55, 1M) | `Neon (xhigh)` (67) \| `Astra (xhigh/max)` (65/67)** |

*\*`Orchestrator (Argon)` (`gemini-pro-orchestrator-g1-pro`) usa o balde semanal Argon (100% isolado de Gemini/Claude), restrito a despacho puro quando `Gemini < 35%`: nunca edita código C99/JS nem julga sem portão. `Argon (high)` permanece estritamente banido (`Slop 65`, `Transp 15`, `28.6m`).*
*\*\*Regra estrita de juiz $\ge$ maker: como o Antigravity expõe `Opus 5.5` apenas até `high` (`58 Eng`, sem `xhigh`/`max`), a auditoria cruzada `>= 59 Eng` (`Sol high`, `Neon medium/high`, `Astra xhigh/max`) permanece estritamente entre **`GPT-6.2 Astra (high/xhigh/max)`** e **`Gemini 4 Neon (high/xhigh)`** — motivo extra para o coordenador auto-chavear para `Argon`/`Opus 5.5` sempre que `Gemini < 35%`, preservando os últimos `%` do Gemini exclusivamente para visual (`Neon medium`) e auditoria cruzada (`Neon high`).*
</routing_table>

<routing_rules>
1. **Oráculo acima ou igual ao implementador (Anti-Inversão + Piso `Omni >= 35`):** quem escreve o oráculo, compacta memória ou audita (`@checker`) precisa de `Omni >= 35` e `Engineering Index >=` do implementador (teto `67 Eng` em `Astra max`/`Neon xhigh`; `Opus 5.5 high` tem teto `58 Eng`, logo não audita `Sol high 59` nem `Astra`/`Neon`). `tools/dispatch.ps1` bloqueia `GPT-6.2 Sol (low/medium)` (`Omni 25/34 < 35`) nos 5 papéis estritos.
2. **Banimentos, Domínio e Restrições AA v5.0.1 (2026-11-21):**
   - **Proibidos:** `Gemini 4 Argon (high)` (`Slop 65`, `Transp 15`, `28.6m`), `Gemini 3.8 Flash` juiz (`Slop 60`, `Omni 23`), `Claude Sonnet 5.5` (`Omni 19–30 < 35`), `Claude Opus 5.5 (low)` (`43 Eng`, `15.8% FC`), `GPT-6.1 Sol` (`obsoleto`), `Gemini 4 Carbon` (`unavailable`). `Opus 5.5 (xhigh/max)` não existem na UI do Antigravity.
   - **Dominados no balde Google:** `Hydrogen (high/xhigh)` consome o mesmo balde Gemini de `Neon` (`620` steps `high` em 7d) e é dominado por `Neon (medium/high)`. Reserve `Hydrogen` exclusivamente para `low` (`@scout`, `1.5m`, `162 tok/s`).
   - **Equilíbrio Automático dos 4 Baldes:** `Astra (xhigh)` lidera implementação C99/GPU (`49.0% FC`, `5.9m`, `33k` tok); `Neon (low/medium/high)` lidera orquestração verde, `1M` ctx, visão multimodal e auditoria cruzada (`65/67 Eng`); `Orchestrator (Argon)` absorve despacho puro quando Gemini cai; `Opus 5.5 (medium/high)` absorve orquestração+inline/`/compact` quando Gemini cai (preferir `medium` se Claude `< 35%`).
   - **`GPT-6.2 Sol (low/medium)` e `GPT-6.1 Terra` (`Omni < 35`):** restritos a tarefas não-estritas; **proibidos** nos 5 papéis estritos.
3. **Regra Anti-Loop de Passos & Auto-Chaveamento (Pareto):** nunca deixe o coordenador fixo em `gemini-4-neon-xhigh`; use `swarm(action="models", all=true)` para checar cotas vivas e `swarm(action="model")` para subir a `gemini-4-neon-high` só em **C/shaders ou auditoria cruzada**, voltando a `medium`/`low` (ou chaveando para `gemini-pro-orchestrator-g1-pro` / `claude-opus-5-5-medium` quando `Gemini < 35%`).
4. **Calibração Codex CLI e Limite de Contexto:** no Codex CLI (`>= 0.169.0`), `tools/dispatch.ps1` roda `advise.py --google 0 --claude 0 --json`, mantendo `gpt-6.2-sol` (`500K`) e `gpt-6.2-astra` (`272K`); mantenha sessões `< 272K` via `/compact` e anote `rota`, modelo/esforço e rodadas ao fechar cada lote.
</routing_rules>
