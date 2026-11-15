# Compactação 2026-11-15 — Lote 2D, limiar de ricochete de `colisao3d`

---
consolidated_by: agent
model: gpt-6.1-sol (medium, failover de haiku/fable)
terminal_state: completed
abstract: "Lote 2D (f977b81): limiar de ricochete, zero exato e cabeçalho; 3 mutantes mortos, APPROVE sem achados, portão 94/94 + 2/2; fila 3D fechada."
summary: "test_colisao_limiar_quique cobre corte abaixo de th, ricochete acima e igualdade. Fecha LOW de 0fb1c13 e Baixa de 5e98bf1; produção intocada, clamp defensivo mantido (R01). Portão em f977b81: desktop 94/94 (181.42s), web 2/2 (1.50s), check_rules 0, test_git_check 2 OK (0.462s)."
keep_tokens: "f977b81, 0fb1c13, Lote 2D, colisao3d, test_colisao_limiar_quique, th, R01, Inline-First, 3 mutantes mortos"
redaction_gate: clean [measured]
---

## Proveniência e estado final

Evidências literais do Lote 2D fornecidas para esta compactação (`rota: memoria`); portão não reexecutado nesta edição documental. Commit `f977b81` (`test(colisao3d): cobrir limiar de ricochete th e limpar cabecalho`), `master`, imediatamente após `29ae947` (compact Lote 2C) e `0fb1c13` (Lote 2C). Cabeça confirmada localmente. Todos os candidatos da fila de colisão 3D fechados.

## Lote 2D (`f977b81`) — limiar e limpeza (`rota: Inline-First`, `Gemini 4 Hydrogen (high)`)

- **Teste novo:** `test_colisao_limiar_quique()` (22 linhas, 0 params) protege `src/vfx_particles3d.c:248-249`: `bounce = 0.5` (`th = 4/3`), `speed = 1.3` exige `vel[1] == 0.0f`, `speed = 1.4` exige `near(vel[1], 0.70f, TOL_V)`; `bounce = 1.0` (`th = 1.0`), `speed = 1.0` exige `near(vel[1], 1.0f, TOL_V)`.
- **Zero exato:** `tests/test_colisao3d.c:105`: `near(sim0()->p[0].vel[1], 0.0f, TOL_V)` substituído por `sim0()->p[0].vel[1] == 0.0f`; fecha LOW de `0fb1c13`. Arquivo `+28/-1`, 143 linhas no total.
- **Cabeçalho:** `tests/test_particles3d.c:1`, `+1/-1`, remove "colisão"; fecha Baixa de `5e98bf1`.
- **Produção:** `src/vfx_particles3d.c` intocado. Guarda defensiva de `cb` em `[1, 2]` na linha 247 mantida intencionalmente: parser em `src/vfx_json3d.c:336` já restringe `bounce` a `[0, 1]` (`R01`). Não há candidato residual para esse clamp.

| Alvo/execução | Saída literal / resultado |
|---|---|
| `git diff --quiet -- src/` no Lote 2D | `0` |
| Pré-teste (cegueira): `th = 2.0f;` em `colisao3d` | sobrevivia (`1/1 Passed`) |
| Mutante 1: `th = 2.0f;`, `ctest --test-dir build/desktop -R "^colisao3d$"` | `FAIL limiar bounce 0.5, \|v.y\| = 1.4 >= 4/3: quica 0.70` e `FAIL limiar bounce 1.0, \|v.y\| = 1.0 == th: quica 1.0` (exit 1), revertido |
| Mutante 2: remoção do corte `th`, `q->vel[1] = -q->vel[1] * b;`, mesmo CTest isolado | `FAIL limiar bounce 0.5, \|v.y\| = 1.3 < 4/3: zera v.y` (exit 1), revertido |
| Mutante 3: `fabsf(q->vel[1]) > th`, mesmo CTest isolado | `FAIL limiar bounce 1.0, \|v.y\| = 1.0 == th: quica 1.0` (exit 1), revertido |
| `tools/dispatch.ps1 -Agent sol -Effort high -Role gate_judge_auditor`, `OpenAI Codex v0.169.0`, `-s read-only`, `49.775` tokens | `APPROVE` (severidade `Nenhuma` em todos os itens) |
| `cmake --workflow --preset desktop` (árvore limpa `f977b81`) | `100% tests passed out of 94 (181.42 sec)` (`colisao3d` `0.02s`, `paridade_sparks` `5.13s`), exit 0 |
| `cmake --workflow --preset web` (árvore limpa `f977b81`) | `100% tests passed out of 2 (1.50 sec)`, exit 0 |
| `python tools/check_rules.py` | `0 violações, 0 exceções usadas`, exit 0 |
| `python tests/test_git_check.py` | `Ran 2 tests in 0.462s` / `OK`, exit 0 |

**Mutantes mortos neste lote:** 3 explícitos, isoladamente em `colisao3d`: limiar constante `2.0f`, remoção do corte e comparação estrita `> th`. Todos revertidos.

**Achados não bloqueantes do checker (abertos):** nenhum; pendências dos Lotes 2B/2C encerradas, com clamp defensivo preservado por decisão R01.

## Verificação da compactação

[measured] Tetos (`.ai/_rules/teto-do-bastao-ed185fde.md`), chars de texto UTF-8 com quebras normalizadas para LF: `CLAUDE.md` 4966, `AGENTS.md` 849, `.ai/index.md` 6314, `PROJECT_MEMORY.md` 3740, `task.md` 2116 (<= 5.000). Bastão mutável 5856 (<= 8.000); prefixo total 17985 (<= 18.000; teto 18.500). Entrada L0 nova: 225 bytes (<= 256). Ponteiro inline de `2026-11-14-01-compact-lote1-sincronia.md` removido; sessão preservada no arquivo histórico regido por `sessions/README.md` (que não possui catálogo individual). Resumos antigos compactados remetem às sessões e ao histórico existentes. `credential_matches: 0`, redaction_gate clean. Somente os quatro arquivos autorizados alterados; nenhum commit nem teste/portão executado nesta compactação.

<verbatim_residue>
- `f977b81`
- `0fb1c13`
- `cmake --workflow --preset desktop`
- `cmake --workflow --preset web`
- `python tools/check_rules.py`
- `python tests/test_git_check.py`
</verbatim_residue>
