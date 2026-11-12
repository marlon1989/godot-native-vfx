---
type: Session
consolidated_by: agent
model: claude-fable-5-2-high
date: 2026-11-12
workstream_id: reflect-fechamento-v0-1-0
terminal_state: completed
abstract: "/reflect de fechamento da v0.1.0: evidências somadas em 0003, roteamento, mutante e ciclo de lote; gotcha novo de sincronia multi-camada; sem commit."
summary: "Experience Pass sobre 7 sessões (2026-11-11-08 a 2026-11-12-08). Três achados aguardam aprovação: paridade Godot fora do portão, lacunas de sincronia em TYPES e TIPOS_DE_CAMADA e tabela de rotas defasada."
keep_tokens: ["sincronia-multi-camada-listas-manuais", "8836515", "22e4dfb", "bed9bdc", "baseline6g", "medir_sparks_runtime", "TIPOS_DE_CAMADA", "gpt-5.6-sol"]
supporting_sessions: [2026-11-11-08, 2026-11-12-01, 2026-11-12-03, 2026-11-12-04, 2026-11-12-06, 2026-11-12-07, 2026-11-12-08]
---

# Sessão 2026-11-12-09 — /reflect: fechamento da v0.1.0

## 1. Roteamento
- **Rota:** `reflexao`. **Modelo:** Claude Fable 5.2 (`high`), 1 rodada, sem checker.
- Sem `git commit` (instrução do usuário). Árvore suja só em `.ai/`, `PROJECT_MEMORY.md` e `task.md`.

## 2. Evidência somada

| Página | Antes | Depois | Sessões somadas |
|---|---|---|---|
| `decisions/0003-triunvirato-automacao-headless-e-failover.md` | 5 | 11 | 11-08, 12-03, 12-04, 12-06, 12-07, 12-08 |
| `_rules/model-routing.md` | 12 | 15 | 11-08, 12-03, 12-08 |
| `gotchas/falso-positivo-sem-mutante-morto.md` | 3 | 9 | 11-08, 12-03, 12-04, 12-06, 12-07, 12-08 |
| `procedures/ciclo-lote-tdd-e-oraculo.md` | 9 | 15 | 11-08, 12-03, 12-04, 12-06, 12-07, 12-08 |

Critério de contagem:
- **0003:** conta a sessão que registra maker despachado com orquestrador como juiz. A 12-07 traz o failover `sol -> fable` num lote real; a 12-08 traz o modo `auto` depois de `22e4dfb`.
- **`model-routing`:** conta só a sessão cuja `rota:` existe na tabela (`oraculo` em 11-08 e 12-03, `gpu-cor` + `js` em 12-08). As rotas `runtime-comparador` (12-04) e `maker-sol` (12-06) e a 12-07 sem rota não revalidam a tabela.
- **Mutante e ciclo de lote:** conta a sessão com mutante morto rodando sozinho e portão registrado (5, 2, 2, 2, 17 e 3 mutantes).
- **Não contada em nenhuma página:** `2026-11-12-01` (Sparks 6/6, `f2ff3c1`). A página não registra maker despachado, rota, mutante nem portão web, e regravou `tests/fixtures/6h/baseline_srgb.txt`.
- O índice dizia `evidence_count: 4` para o procedimento; o arquivo tinha 9. Índice corrigido para 15.

## 3. Páginas novas e alteradas
- **Gotcha novo:** `.ai/gotchas/sincronia-multi-camada-listas-manuais.md` (`evidence_count: 2`, sessões 12-07 e 12-08). Passou no portão estrutural: um H1, sem heading repetido, sem placeholder.
- **Gotcha do mutante:** `applies_to` ganhou `tests/**/*.py` e a evidência da 11-08 (teste de seed ausente e duplicada passando pela causa errada).
- **Procedimento:** passo 1 ganhou a cláusula do teto de SE: passou do teto, aumenta as seeds (24 em 2026-11-10-04, 96 para 144 em 2026-11-11-08).
- **`concepts/historico-e-decisoes.md`:** seção "Fechamento da v0.1.0" com commit, portão reportado e sessão de cada lote.
- **Teto de 240 bytes:** `summary:` encurtado em `_rules/critical-constraint.md`, `decisions/0001`, `0002`, `0003` e `gotchas/bash-heredoc-corrompe-escapes.md`, sem mudar o sentido.
- **Índice:** saíram os dois compacts intermediários e o `/reflect` de 2026-11-11-07; entraram a 12-08 e esta sessão.
- **Promoção subtrativa:** nenhuma. `<promoted_rules>` tem 6 de 15; o gotcha novo não é amplo (só vale para lote que cria tipo de camada ou campo).

## 4. Achados que aguardam aprovação (nenhum foi aplicado)
1. **Paridade Godot fora do portão.** `CMakeLists.txt` registra `comparar_sparks` e `comparar_projectile_impact_late` apontando para `tests/test_comparar_*.py`, que são testes unitários do comparador. Não achei `add_test` que rode `medir_sparks_runtime` ou `medir_projectile_impact_late_runtime` contra `tests/fixtures/godot_ref/`. O 6/6 e o 12/12 são medições manuais; uma regressão de física é pega pelo snapshot `baseline6g`, e quando o snapshot é regravado de propósito (como em `f2ff3c1`) nada obriga a medir a paridade de novo.
2. **Constante calibrada contra o próprio oráculo.** `q->base *= 0.70f` em `collide()` (`src/vfx_particles3d.c:253`) entrou em `f2ff3c1` para trazer `VFX_Sparks02 q16` de 53,29 para 48,67; a razão ficou em 1,131, a 0,019 do teto de 1,15. A sessão 12-01 não registra mutante para essa linha.
3. **Lacunas de sincronia** (detalhe no gotcha novo): `TYPES` de `tests/test_set_param.c` tem 6 entradas e `SCHEMA` tem 7 chaves; `TIPOS_DE_CAMADA` de `web/timeline.js` não oferece os tipos 3D.
4. **Tabela de rotas defasada da esteira.** `sonnet` é o maker padrão do modo `auto` desde `22e4dfb` e não tem linha na tabela; a regra "oráculo acima do implementador" não foi seguida em 12-03 (rota `oraculo` com maker `Sol high`; o juiz foi o próprio orquestrador, sem checker um degrau acima); `tools/dispatch.ps1` mapeia `sol` para `gpt-5.6-sol` e a tabela fala em `GPT-6.1 Sol`.
5. **46 páginas de sessão com `summary:` acima de 240 bytes** (de 251 a 667). Não foram encurtadas: `sessions/README.md` fixa 500 bytes para o L1 de sessão e cortar perderia registro histórico. Fora de `sessions/`, zero campos acima de 240 bytes.

## 5. Tetos medidos
- `CLAUDE.md`: 4.206 chars | `AGENTS.md`: 501 chars | `.ai/index.md`: 6.697 chars.
- `PROJECT_MEMORY.md`: 4.023 chars | `task.md`: 2.992 chars ($\le 5.000$).
- Bastão mutável (`PROJECT_MEMORY.md` + `task.md`): **7.015 chars** ($\le 8.000$).
- Soma inline total: **18.419 chars** ($\le 18.500$).
- Frontmatter `abstract:` / `summary:` fora de `sessions/`: **0 campos acima de 240 bytes**.

## 6. Portão
- [measured] `python tools/check_rules.py`: `0 violações, 0 exceções usadas` (exit 0).
- [measured] `python tests/test_git_check.py`: `Ran 2 tests ... OK` (exit 0).
- [measured] `cmake --workflow --preset desktop`: `88/88 PASS` (exit 0).
- [measured] `cmake --workflow --preset web`: `2/2 PASS` (exit 0).
