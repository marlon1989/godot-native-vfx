# Compactação 2026-11-15 — Lote 2B, extração `colisao3d` (`Candidato 2B`)

---
consolidated_by: agent
model: claude-haiku-5-5
terminal_state: completed
abstract: "Lote 2B (5e98bf1) extrai colisao3d para tests/test_colisao3d.c, cobre base *= 0.70 e subida abaixo do chão; 3 mutantes mortos, portão 94/94 + 2/2 PASS, 2 candidatos novos abertos."
summary: "Candidato 2B fechado: test_colisao ganhou scale 2 (1.40 com chão, 2.0 sem) e test_colisao_subindo_abaixo_do_chao protege vel[1] >= 0. Mutantes base *= 1.0f, base = 0.70f e remoção do return foram mortos isoladamente. Auditoria gate_judge_auditor APPROVE com 2 achados não bloqueantes abertos. Portão em 5e98bf1: desktop 94/94 (406.00s), web 2/2 (3.25s), check_rules 0, test_git_check 2 OK."
keep_tokens: "5e98bf1, Lote 2B, colisao3d, test_colisao3d.c, test_colisao, test_chao_nao_zero, test_chao_sem_collision, test_colisao_subindo_abaixo_do_chao, q->base *= 0.70f, vfx_particles3d.c, gate_judge_auditor, Inline-First"
redaction_gate: clean [measured]
---

## Proveniência e estado final

[measured] Evidências colhidas nesta sessão sobre o commit `5e98bf1` (`master`), imediatamente após `3781f4b` (compact Lote 2A) e `f32644b` (Lote 2A). `git show --stat 5e98bf1`: `tests/test_colisao3d.c` +102; `tests/test_particles3d.c` -48. `git diff --quiet -- src/` -> `0`. `Candidato 2B` fechado; restam dois candidatos abertos (ver Lote 2B abaixo).

## Lote 2B (`5e98bf1`) — extração `colisao3d` (`rota: Inline-First`, `Gemini 4 Hydrogen (high)`)

- **Extração:** `test_colisao`, `test_chao_nao_zero` e `test_chao_sem_collision` saíram de `tests/test_particles3d.c` (496 -> 448 linhas) para o novo `tests/test_colisao3d.c` (102 linhas).
- **Base de escala:** `"scale":{"min":2,"max":2}` em `test_colisao` (`size[0] == 1.40f` com chão, `2.0f` sem chão) protege `q->base *= 0.70f` em `src/vfx_particles3d.c:253`.
- **Subida abaixo do chão:** novo `test_colisao_subindo_abaixo_do_chao` protege `if (q->vel[1] >= 0) return;` em `src/vfx_particles3d.c:246`.
- **Código de produção:** `src/vfx_particles3d.c` intocado.

| Alvo/execução | Saída |
|---|---|
| Teste original em `particles3d` (antes da extração) | `q->base *= 1.0f;` sobrevivia (`1/1 Passed`) |
| `ctest --test-dir build/desktop -R "^colisao3d$"` com mutante `q->base *= 0.70f;` -> `q->base *= 1.0f;` | `FAIL colisão: base *= 0.70 reduz escala 2 para 1.40` (exit 1), revertido |
| Mutante `q->base *= 0.70f;` -> `q->base = 0.70f;` | `FAIL colisão: base *= 0.70 reduz escala 2 para 1.40` (exit 1), revertido |
| Mutante: remoção de `if (q->vel[1] >= 0) return;` | `FAIL subindo abaixo do chão: mantém v.y = 6` e `FAIL subindo abaixo do chão: preserva escala 2` (exit 1), revertido |
| `tools/dispatch.ps1 -Role gate_judge_auditor -OpenAIQuota 20` (promovido por anti-inversão a `claude fable medium`, read-only) | `APPROVE` (0 bloqueios) |
| `cmake --workflow --preset desktop` (árvore final `5e98bf1`) | `100% tests passed out of 94 (406.00 sec)`, incl. `#3 colisao3d` `0.68s` e `#65 paridade_sparks` `8.07s`, exit 0 |
| `cmake --workflow --preset web` (árvore final `5e98bf1`) | `100% tests passed out of 2 (3.25 sec)`, exit 0 |
| `python tools/check_rules.py` | `0 violações, 0 exceções usadas`, exit 0 |
| `python tests/test_git_check.py` | `Ran 2 tests in 0.955s` / `OK`, exit 0 |

**Achados não bloqueantes do checker (abertos):**
- Média: `src/vfx_particles3d.c:246` — mutante `>= 0` -> `> 0` sobrevive, porque o teste usa `v.y = 6` e não cobre a fronteira `v.y == 0` abaixo do chão.
- Baixa: `src/vfx_particles3d.c:247-249` (`th = 2.0f / cb` e clamp de `cb`) sem teste dedicado; `tests/test_particles3d.c:1` ainda cita "colisão" no cabeçalho.

## Verificação da compactação

[measured] Varredura regex de credenciais nos 5 arquivos de memória e na própria página (`credential_matches: 0`, `exit=0`). Tetos (`teto-do-bastao-ed185fde.md`), em chars: `task.md` 1978 (<= 5.000); `PROJECT_MEMORY.md` + `task.md` 6082 (<= 8.000); prefixo total 18255 (<= 18.500). Entrada L0 em `.ai/index.md` com 238 bytes (<= 256). Linha mais antiga de `## Sessões` (`2026-11-12-09-reflect`) removida para caber no teto.

<verbatim_residue>
- `5e98bf1`
- `f32644b`
- `cmake --workflow --preset desktop`
- `cmake --workflow --preset web`
- `python tools/check_rules.py`
- `python tests/test_git_check.py`
</verbatim_residue>
