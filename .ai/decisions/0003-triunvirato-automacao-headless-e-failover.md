# Triunvirato de automação headless com escalação dinâmica e failover inter-provedor

---
type: Decision
title: "Triunvirato de automação headless com escalação dinâmica e failover inter-provedor"
tier: semantic
applies_to: ["tools/**/*", "task.md", ".ai/**/*"]
paths: ["tools/dispatch.ps1", ".ai/_rules/model-routing.md"]
enforced_by: none
abstract: "Esteira 4 Baldes Tri-Provedor: Antigravity (Neon/Hydrogen + Argon separado + Claude Opus 5.5 separado com Orchestrator configurável) + Codex CLI (GPT-6.2 Sol/Astra via dispatch.ps1 --google 0 --claude 0)."
summary: "Decisão de 2026-11-11 (atualizada em 2026-11-21 com Orchestrator configurável Neon/Argon/Opus 5.5): 4 baldes independentes, revisão cruzada tri-provedor (Astra/Neon/Opus 5.5) e isolamento Codex CLI em dispatch.ps1."
evidence_count: 15
supporting_sessions: [2026-11-11-04, 2026-11-11-05, 2026-11-11-06, 2026-11-11-07, 2026-11-11-08, 2026-11-12-03, 2026-11-12-04, 2026-11-12-06, 2026-11-12-07, 2026-11-12-08, 2026-11-13-01, 2026-11-14-01]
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

## Contexto e Fricção Superada
Até 2026-11-10, o desenvolvedor atuava manualmente como intermediário de clipboard entre o orquestrador (Antigravity/Gemini) e os agentes de implementação (Claude Code e Codex). Isso gerava fricção cognitiva, atraso de ciclo e vulnerabilidade quando a janela de 5h do Claude Pro era atingida.

## Decisão Original (2026-11-11 — Histórica, superada pela seção de 2026-11-17)

> *Nota de ciclo de vida:* esta seção registra a decisão histórica do triunvirato Claude + Codex + Antigravity e foi **substituída integralmente** por `## Reestruturação 2026-11-17 — Dual-Engine sem Claude Code` abaixo.
1. **Execução Headless Claude + Codex:** O Antigravity (`Gemini 4 Hydrogen` na UI/orquestração/inspeção visual) executa subagentes de terminal em background via `tools/dispatch.ps1` usando apenas Claude Code CLI e Codex CLI (`gemini` CLI está em modo `gemini-api-key`, fora do plano de assinatura).
2. **Shims Globais:** Os executáveis oficiais de Claude Code e Codex CLI são expostos globalmente no `%PATH%` via `AppData\Roaming\npm\` (`claude.ps1`, `codex.ps1`).
3. **Escalação Bidimensional (Modelo x Esforço — AA v5.0.1):**
   - Tarefas mecânicas / `@scout`: `Gemini 4 Hydrogen (low)` (UI) ou `Claude Haiku 5.5 (low)` / `gpt-6-luna (low)` (headless).
   - JS / painel / testes / visual / portão: `Gemini 4 Hydrogen (high)` (UI; regra anti-loop: > 40–60 passos escala para `Fable low/medium`) ou `GPT-6.1 Sol (high)` (55 Eng, headless; `xhigh` preservado para `gate_judge_auditor`).
   - Contratos e código crítico C99/GPU: `Claude Fable 5.2 (medium)` (`F60%` → `low`); `/reflect` e oráculo Godot: `Fable 5.2 (high)`.
   - Auditoria e `/compact`: `GPT-6.1 Sol` usa o slug `gpt-6.1-sol` na conta ChatGPT Plus (`codex-cli >= 0.169.0`, preservando `xhigh`/`max`) e guarda anti-inversão (se `O:25%` rebaixar para `Sol medium`, `Eng 52`, promove o auditor para `Fable low/medium`).
   - Banidos/obsoletos: `Fable xhigh`, `Gemini 3.8 Flash` como juiz, `Gemini 4 Argon (high/medium)`, `Claude Sonnet 5.5` (`obsoleto`) e `Gemini 4 Carbon` (`unavailable`).
4. **Roteamento Auto por Cota, Read-Only Explícito e Failover em Cadeia:**
   Em modo `auto`, o `tools/dispatch.ps1` resolve o papel para seleção de modelo (via `-Role` ou classificação do prompt), consulta `pipeline-advisor/scripts/advise.py --google 0 --json`, aplica teto `high` em `standard_feature_coder`/`terminal_automation_agent`, aplica guarda anti-inversão em `gate_judge_auditor` e aciona failover em rate limit, auth ou `model_not_found` (`fable -> sol -> haiku`, `sol -> fable -> haiku`, `haiku -> fable -> sol`, respeitando teto `high` no fallback `fable`). Modo read-only (`--tools Read,Grep,Glob --strict-mcp-config` no Claude e `-s read-only` no Codex) e contrato de auditor são ativados apenas por `-Role gate_judge_auditor` ou `-ReadOnly` explícitos.

## Consequência Aceita
O orquestrador passa a atuar como juiz rigoroso de portão e mutações, enquanto os executores trabalham de forma autônoma e assíncrona.

## Revalidação 2026-11-14

[measured] `90282db`: arrays `[string[]]` em `tools/dispatch.ps1:194,224` corrigem unboxing unitário no pwsh; smoke `codex exec -Role standard_feature_coder` OK (5.900 tokens). Lote 1B via dispatch: GPT-6.1 Sol high; auditorias 1A/1B `gate_judge_auditor`, gpt-6.1-sol xhigh read-only: APPROVE. Evidências históricas fornecidas pelo usuário em `.ai/sessions/2026-11-14-01-compact-lote1-sincronia.md`.

## Reestruturação 2026-11-17 — Dual-Engine sem Claude Code (Codex CLI + Gemini Antigravity)

1. **Remoção do Provedor Anthropic:** Usuário perdeu acesso ao Claude Code. `pipeline-advisor/resources/access_profile.json` define `providers_available.Anthropic = false` (com `Gemini 4 Carbon` ainda indisponível) e `scripts/advise.py` honra `providers_available` tanto no roteamento pontual quanto no `--matrix`.
2. **Divisão Empírica (AA v5.0.1):**
   - **Gemini Antigravity (UI / inline / subagentes nativos):** `Gemini 4 Hydrogen (high)` (57 Eng, FC 36.3%, TB 54.0%, Omni 44, 6.0m, 236 tok/s) opera como orquestrador, planejador, feature coder JS/refactor e inspetor multimodal; `Hydrogen (xhigh)` (60 Eng, FC 39.0%, Omni 46, 13.0m) assume `deep_oracle_reflect` e auditoria cruzada crítica; `Hydrogen (low)` (36 Eng, 1.3m) faz `@scout`/busca; `Gemini 4 Argon (medium)` fica condicional (multimodal/fallback emergencial com portão obrigatório) e `Argon (high)` permanece banido (`Slop 65`, `28.6m`).
   - **Codex CLI (`tools/dispatch.ps1`, `codex-cli >= 0.169.0`):** `GPT-6.1 Sol` (`xhigh` 57 Eng / `Slop 10` / `Transp 78`) assume `systems_critical_coder` (revisado por `Hydrogen xhigh` ou `Sol max`) e `@checker` Read-Only (`-s read-only`); `Sol (high)` (55 Eng, 6.6m) faz feature/terminal headless; `Sol (medium)` (52 Eng, `Org 65`, 3.8m) faz `/compact`. `GPT-6.1 Terra` (`Omni 28–30 < 35`) é restrito a fallback não-estrito (`standard_feature_coder`, `terminal_automation_agent`, `bulk_mechanical_worker`), proibido em auditoria ou código crítico.
3. **Anti-Inversão & Handoff:** Como `O:25%` rebaixa `advise.py` para `Sol (medium)` (`52 Eng`) em `gate_judge_auditor`, `tools/dispatch.ps1` mantém `Sol (high/xhigh)` ou sinaliza handoff para `Gemini 4 Hydrogen (high/xhigh)` no Antigravity se OpenAI falhar/esgotar cota.

## Atualização 2026-11-17 (Lote GPT-6.2 + Orchestrator Argon)

1. **Codex CLI (`0.169.0`, já atualizada) e AA 2026-11-17:** `benchmarks_modelos.json` agora contém os 10 pontos empíricos de `GPT-6.2 Astra` (`51/60/64/65/67 Eng`, `39–50 Omni`, `49.0% FC` em `xhigh`, `33k` tokens Eng) e `GPT-6.2 Sol` (`44/56/59/60/61 Eng`, `25/34/38/39/40 Omni`, `32k` tokens Eng), além da atualização de `Hydrogen` (`172–179 tok/s`, `7.9–14.9m`). Como `GPT-6.2 Sol (low/medium)` caiu para `Omni 25/34 < 35`, `advise.py` (com peso de queima de cota em assinatura) e `tools/dispatch.ps1` bloqueiam `Sol low/medium` nos 5 papéis estritos (incluindo `/compact` → `Sol high` `59 Eng / Omni 38`), usam `Astra (xhigh/high)` em código crítico/oráculo/auditoria (`teto 67 Eng`) e reservam `Sol (high)` para rotina.
2. **Avaliação de `Orchestrator (Argon)` (`gemini-pro-orchestrator-g1-pro`):** compartilha o balde semanal da família Argon (`92%` vs `89%` de `Hydrogen`, com resets distintos). Sem benchmark próprio publicado e com o precedente de `Argon high` banido como coder/juiz (`FC 25.7%`, `Slop 65`, `Transp 15`, mas líder em `AutomationBench 77.5%`), entra como **`condicional` restrito a `orchestrator_dispatcher` quando a cota `Hydrogen` cair (`< 35%`)** — enquanto `Argon (medium)` fica restrito a fallback visual/UI; nenhum dos dois atua como coder C99/JS direto nem juiz cego sem portão verde.

## Atualização 2026-11-18 (Lote Gemini 4 Neon — AA v5.0.1 v2.2.0)

1. **Entrada do `Gemini 4 Neon` (`1M` ctx, multimodal nativo, `$3/$15`):** calibrados os 4 níveis (`low`: `52 Eng`/`49 Omni`/`76.0% Auto`/`3.7m`/`$0.75`; `medium`: `61 Eng`/`51 Omni`/`77.8% Auto`/`8.3m`/`$1.90`; `high`: `65 Eng`/`54 Omni`/`79.2% Auto`/`14.8m`/`$3.74`; `xhigh`: `67 Eng`/`55 Omni`/`79.3% Auto`/`63.6% TB4`/`44.4% FC2`/`21.5m`/`121k` tok Eng/`$6.44`) em `benchmarks_modelos.json` (`v2.2.0`, 68 configs) e na skill global `pipeline-advisor`.
2. **Impacto Estrutural na Esteira Dual-Engine:**
   - **Revisão cruzada real desbloqueada (`65–67 Eng`):** `Neon high` (`65 Eng`, `54 Omni`) e `Neon xhigh` (`67 Eng`, `55 Omni`) igualam `GPT-6.2 Astra xhigh/max` em Engineering e superam em Omniscience (`+5 a +6 pts`), eliminando a obrigação de auto-auditoria `Astra -> Astra`.
   - **Substituição no balde Google:** `Neon low` supera `Hydrogen medium` em `orchestrator_dispatcher` (`+3 Eng`, `+7 Omni`, `+4pp Auto`, mais rápido e mais barato); `Neon medium` supera `Hydrogen high` em `multimodal_visual_inspector` (`+4 Eng`, `+7 Omni`, mesmo tempo/custo); `Neon high` domina `Hydrogen xhigh` (`+5 Eng`, `+8 Omni` no mesmo tempo `14.8m`); `Hydrogen low` segue líder imbatível em `bulk_mechanical_worker` (`1.5m`, `162 tok/s`).
   - **Calibração `advise.py` e régua de subida:** reduzido double-counting de `tok_s` em `orchestrator_dispatcher` (elevando `AutoBench`/`Omniscience`) e adicionado `Omniscience` em `multimodal_visual_inspector`, mantendo `GPT-6.2 Astra xhigh` como coder C99 crítico (`49.0% FC`, `5.9m`, `33k` tok) e `GPT-6.2 Sol high/xhigh` na rotina Codex. No Antigravity, o gatilho explícito para subir `Neon medium → high` é **tarefas em C e shaders** (além de auditoria cruzada sobre `Astra xhigh`).

## Atualização 2026-11-21 (Orquestrador Configurável + Auto-Chaveamento `swarm` + 4 Baldes)

1. **Verificação Empírica via `swarm(action="models", all=true)`:** O Antigravity expõe **3 baldes independentes** com cotas legíveis ao vivo — Gemini Models (`Neon`/`Hydrogen` `low..xhigh`), Gemini 4 Argon semanal (`gemini-pro-orchestrator-g1-pro` / `Argon medium`) e Claude/GPT (`claude-opus-5-5-{low,medium,high}` apenas — **`xhigh`/`max` não existem na UI**) — além do **4º balde no Codex CLI**.
2. **Roteamento Automático pelo Coordenador:** Para eliminar a troca manual por tarefa no dropdown, o coordenador lê as cotas vivas com `swarm(action="models", all=true)` e despacha workers no modelo exato via `swarm(action="add", model="...")` ou via `tools/dispatch.ps1` (Codex CLI). Testado em execução (`[measured]`): `swarm(action="model")` exige swarm ativo (`no swarm yet; add a worker to start one`), portanto no chat avulso o usuário mantém um padrão fixo e o coordenador só emite alerta de troca em 1 linha se o balde atual cruzar `< 15%`.
3. **Ativação Seletiva de `Claude Opus 5.5` no `pipeline-advisor` & Isolamento Codex:** `access_profile.json` reabilita `Anthropic: true` via `override_active_families: ["Claude Opus 5.5"]` excluindo `Fable 5.2`, `Haiku 5.5`, `Sonnet 5.5` (`Omni <= 30 < 35`) e `claude-opus-5-5-{low,xhigh,max}`. Como `Opus 5.5 high` tem teto `58 Eng`, a auditoria cruzada `>= 59 Eng` permanece estritamente `Astra` $\leftrightarrow$ `Neon`. `tools/dispatch.ps1` passa `--google 0 --claude 0` ao `advise.py` para manter o Codex CLI 100% isolado.
