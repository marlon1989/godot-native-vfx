---
date: 2026-11-17
route: memoria
role: memory_compactor
consolidated_by: agent
model: gpt-6.2-sol (high)
from_agent: compact (GPT-6.2 Sol high)
workstream_id: v020-hdr-linear
terminal_state: completed
last_commit: 1dcecde
abstract: "Lote 3 move red-as-alpha linear para RGBA16F e u_red_alpha (ad34a6d). A esteira migra para GPT-6.2 e recebe calibração AA (67e6dc9, 1dcecde)."
summary: "O Lote 3 mantém o salto de .mips no modo linear. O snapshot registra RED, mutante e portão histórico de 94/94 desktop e 2/2 web. A esteira registra Argon condicional, piso Omni 35 nos papéis estritos, teto Codex de 67 Eng e Sol high para memory_compactor."
keep_tokens: ["67e6dc9", "ad34a6d", "1dcecde", "R-H3-02", "TEX_TRAIL_RED_LINEAR", "u_red_alpha", "task-259", "task-290", "task-367", "SUB_BURN_WEIGHT"]
redaction_gate: clean [measured]
---

# Compact — Lote 3 de trail3d linear e calibração da esteira GPT-6.2

## Proveniência

[measured] Checkout inicialmente limpo. `git log -n 4 --stat` confirmou `1dcecde`, `ad34a6d`, `67e6dc9` e `3e7adc6`, nessa ordem, e as estatísticas dos commits abaixo. As medições de CLI, GPU, benchmarks, checkers e portões foram fornecidas pelo usuário.

## Migração para GPT-6.2 e Orchestrator Argon condicional

[measured] `67e6dc9` (`chore(pipeline): atualizar esteira para GPT-6.2 Sol/Astra e Orchestrator Argon condicional`), 5 arquivos, `+106/-61`. Arquivos `.ai/_rules/model-routing.md`, `.ai/decisions/0003-triunvirato-automacao-headless-e-failover.md`, `.ai/index.md`, `CLAUDE.md` e `tools/dispatch.ps1`.

[measured, fornecido] Codex CLI `0.169.0` era a versão mais recente à data da sessão. Exibia `gpt-6.2-sol` (contexto 500K, smoke low de 2.458 tokens, `EXIT_SOL=0`) e `gpt-6.2-astra` (contexto 272K, smoke low de 16.103 tokens, `EXIT_ASTRA=0`).

[measured, fornecido] Orchestrator (Argon) (`gemini-pro-orchestrator-g1-pro`) compartilha a cota semanal da família Argon. Cotas observadas de 92% para Argon e 89% para Hydrogen. Entrou como opção condicional para `orchestrator_dispatcher` quando a cota Hydrogen fica abaixo de 35%.

[measured, fornecido] Checker pré-correção da `task-259`, `gpt-6.2-sol` xhigh, retornou BLOCK com 5 achados, todos corrigidos inline com centralização de `Assert-StrictRouteGuard`. Pós-edição, `check_rules` registrou 0 violações e `test_git_check` registrou 2 OK (0.434s pré e 0.345s pós).

## Lote 3 — red-as-alpha linear em RGBA16F

[measured] `ad34a6d` (`fix(trail3d): mover use_red_as_alpha linear para RGBA16F e u_red_alpha (Lote 3)`), 5 arquivos, `+99/-57`. Arquivos `PLANO_VFX.md`, `src/vfx_3d.c`, `src/vfx_3d.h`, `src/vfx_trail3d.c` e `tests/test_draw_trail3d.c`.

[measured, fornecido] GPT-6.2 Sol xhigh, `task-290`, 77.133 tokens. `TEX_TRAIL_RED_LINEAR` pula `red_as_alpha` na CPU e mantém o salto de `.mips` (R-H3-02). `__vfx_trail_lin` usa o uniform `u_red_alpha` após `rlDrawRenderBatchActive()`. A função `vfx_s2l_byte` foi removida.

[measured, fornecido] RED pré-edição saiu com `exit 1`. Na camada 1, obteve `(0,0,0)` e esperava `(6,6,6)`. Na camada 2, obteve `(13,13,13)` e esperava `(11,11,11)`. O mutante que omitia a escrita de `0.0` em `u_red_alpha` saiu com `exit 1`, com `(6,6,6)` vs `(6,0,0)` e `(11,11,11)` vs `(11,0,0)`. O mutante foi revertido.

[measured, fornecido] Checker Gemini 4 Hydrogen (`34560004`) retornou APPROVE sem achados. O portão `task-290` na árvore commitada obteve desktop `94/94 PASS` (250.25s) e web `2/2 PASS` (3.09s). A rechecagem local daquela tarefa registrou `test_draw_trail3d` PASS, `--linear-red-dark` PASS, `check_rules` com 0 violações e `test_git_check` com 2 OK (0.742s pré e 0.767s pós).

## Calibração pelos benchmarks AA de 2026-11-17

[measured] `1dcecde` (`chore(pipeline): calibrar esteira com benchmarks AA 2026-11-17 (GPT-6.2 Astra/Sol + Hydrogen)`), 5 arquivos, `+1024/-86`. Arquivos `.ai/_rules/model-routing.md`, `.ai/decisions/0003-triunvirato-automacao-headless-e-failover.md`, `CLAUDE.md`, `benchmarks_modelos.json` e `tools/dispatch.ps1`. Os arquivos globais `access_profile.json` e `advise.py` foram informados pelo usuário e ficam fora do git do workspace.

[measured, fornecido] Dados AA de 2026-11-17.

| Modelo | Esforço | Medições |
| --- | --- | --- |
| GPT-6.2 Astra | xhigh | 65 Eng, 49.0% FC, 64.1% TB, 48 Omni, 5.9m, $2.52 |
| GPT-6.2 Astra | max | 67 Eng, 33k tokens Eng |
| GPT-6.2 Astra | high | 64 Eng, 4.8m |
| GPT-6.2 Astra | medium | 60 Eng, 3.7m |
| GPT-6.2 Sol | high | 59 Eng, 58.6% TB, 40.2% FC, 38 Omni, 4.3m, $0.56 |
| GPT-6.2 Sol | xhigh | 60 Eng, 39 Omni, 5.1m |
| GPT-6.2 Sol | max | 61 Eng, 32k tokens Eng |
| GPT-6.2 Sol | low / medium | 25 / 34 Omni, ambos abaixo de 35 |
| Hydrogen | high | 57 Eng, 179 tok/s, 7.9m |
| Hydrogen | xhigh | 60 Eng, 172 tok/s, 14.9m, 132k tokens Eng |

[measured, fornecido] GPT-6.1 Sol foi marcado obsoleto. `advise.py` passou a usar `SUB_BURN_WEIGHT` em modo subscription. `dispatch.ps1` bloqueia Omni abaixo de 35 nos cinco papéis estritos, define GPT-6.2 Sol high para `memory_compactor` e mantém teto Codex de 67 Eng.

[measured, fornecido] Dry-runs da `task-367` OK (`E_OMNI=2` em Sol medium no `/compact` e `E_68=2`). Paridade JSON de 64 modelos. `check_rules` registrou 0 violações e `test_git_check` registrou 2 OK (0.734s pré e 0.821s pós).

## Handoff

Workstream `v020-hdr-linear` encerrada com `active_lote: null`. O Lote 3 corrigiu o Low de `main()` em `tests/test_draw_trail3d.c`. A oferta devolvida ao coordenador inclui o ajuste opcional de `test_internal_slots` em `tests/test_draw_trail3d.c` e DICAS em `web/painel.js`.

A ressalva de SwiftShader em C-H1-03 consta em `PLANO_VFX.md` e no snapshot `2026-11-17-02-compact-v020-hdr-c-h1-03-r-h1-04.md`. O Lote 3 cobre `use_red_as_alpha` em `srgb`. O `PLANO_VFX.md` registra o contrato `S_SEM`/`u_hdr` preexistente de R-H1-04 em `srgb`.

A sessão `2026-11-15-03` sai do índice L0 e segue no arquivo histórico apontado por `.ai/sessions/README.md`.

<verbatim_residue>
- `ad34a6d`
- `1dcecde`
- `cmake --workflow --preset desktop && cmake --workflow --preset web` (portão histórico fornecido)
</verbatim_residue>
