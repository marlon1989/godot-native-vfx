# Compactação 2026-11-15 — Lote 2C, fronteira `vel.y == 0` de `colisao3d` (`Candidato 1`)

---
consolidated_by: agent
model: claude-haiku-5-5
terminal_state: completed
abstract: "Lote 2C (0fb1c13) cobre a fronteira vel.y == 0 abaixo do chão em colisao3d; 1 mutante morto (vel[1] > 0), APPROVE com 1 LOW não bloqueante, portão 94/94 + 2/2 PASS."
summary: "Candidato 1 fechado: test_colisao_deslizante_abaixo_do_chao protege if (q->vel[1] > 0) return; em src/vfx_particles3d.c:246. Mutante morto isoladamente em colisao3d. Auditoria gate_judge_auditor APPROVE, 0 bloqueios, 1 LOW em tests/test_colisao3d.c:105. Portão em 0fb1c13: desktop 94/94 (350.80s), web 2/2 (3.06s), check_rules 0, test_git_check 2 OK (1.339s)."
keep_tokens: "0fb1c13, Lote 2C, colisao3d, test_colisao3d.c, test_colisao_deslizante_abaixo_do_chao, vel[1] > 0, vfx_particles3d.c, gate_judge_auditor, Inline-First, 1 mutante morto"
redaction_gate: clean [measured]
---

## Proveniência e estado final

[measured] Evidências sobre o commit `0fb1c13` (`master`), imediatamente após `ba9f938` (compact Lote 2B) e `5e98bf1` (Lote 2B). `git show --stat 0fb1c13`: `tests/test_colisao3d.c | 15 +++++++++++++++` (`15 insertions`, 0 deletions). `wc -l tests/test_colisao3d.c` -> `117`. `git diff --quiet 5e98bf1 0fb1c13 -- src/` -> `0`. `Candidato 1` fechado; restam os candidatos de limiar e limpeza (ver `task.md`).

## Lote 2C (`0fb1c13`) — fronteira `vel.y == 0` (`rota: Inline-First`, `Gemini 4 Hydrogen (high)`)

- **Teste novo:** `test_colisao_deslizante_abaixo_do_chao()` (12 linhas) em `tests/test_colisao3d.c`: `direction [1,0,0]`, `speed 6`, `transform` y `-0.5`, `scale 2`, `bounce 0.5`, `friction 0.25`, `"floor":0`. Verifica em `vfx_seek(1)`: `pos[1] == 0.0f`, `vel[0] == 6.0f`, `vel[1] == 0.0f`, `size[0] == 2.0f`.
- **Produção:** `src/vfx_particles3d.c` intocado.
- **Alvo do mutante:** `if (q->vel[1] > 0) return;` em `src/vfx_particles3d.c:246` (no original, `>= 0`).

| Alvo/execução | Saída |
|---|---|
| Pré-teste (cegueira): mutante `if (q->vel[1] > 0) return;` com a suíte de `colisao3d` anterior | sobrevivia (`1/1 Passed`) |
| `ctest --test-dir build/desktop -R "^colisao3d$"` com `test_colisao_deslizante_abaixo_do_chao` e mutante `>= 0` -> `> 0` | `FAIL fronteira v.y == 0: mantém v.x = 6 sem atrito` e `FAIL fronteira v.y == 0: preserva escala 2` (exit 1), revertido |
| `tools/dispatch.ps1 -Agent fable -Effort medium -Role gate_judge_auditor` (read-only) | `APPROVE` (0 bloqueios; 0 HIGH/MEDIUM; 1 LOW não bloqueante) |
| Achado LOW em `tests/test_colisao3d.c:105` | `near(vel[1], 0.0f, TOL_V)` aceita resíduo mínimo `+1e-8`; fixar `vel[1] == 0.0f` exato fica como opcional em lote futuro |
| `cmake --workflow --preset desktop` (árvore limpa `0fb1c13`) | `100% tests passed out of 94 (350.80 sec)`, incl. `colisao3d` `0.05s` e `paridade_sparks` `6.89s`, exit 0 |
| `cmake --workflow --preset web` (árvore limpa `0fb1c13`) | `100% tests passed out of 2 (3.06 sec)`, exit 0 |
| `python tools/check_rules.py` | `0 violações, 0 exceções usadas`, exit 0 |
| `python tests/test_git_check.py` | `Ran 2 tests in 1.339s` / `OK`, exit 0 |

**Mutantes mortos neste lote:** 1 (`vel[1] > 0`), com 2 falhas literais de `colisao3d`.

**Achados não bloqueantes do checker (abertos):**
- Baixa: `tests/test_colisao3d.c:105` — tolerância `TOL_V` aceita `+1e-8`; opcional exigir `vel[1] == 0.0f` exato.
- Baixa (herdada do Lote 2B): `src/vfx_particles3d.c:247-249` (`th = 2.0f / cb` e clamp de `cb`) sem teste dedicado; `tests/test_particles3d.c:1` ainda cita "colisão" no cabeçalho.

## Verificação da compactação

[measured] Tetos (`teto-do-bastao-ed185fde.md`), em chars: `task.md` 2156 (<= 5.000); `PROJECT_MEMORY.md` + `task.md` 6213 (<= 8.000); prefixo total 18364 (`CLAUDE.md` 4966 + `AGENTS.md` 849 + `.ai/index.md` 6336 + `PROJECT_MEMORY.md` 4057 + `task.md` 2156; <= 18.500). Entrada L0 em `.ai/index.md` com 235 bytes (<= 256). Linha mais antiga de `## Sessões` (`2026-11-13-01-compact-routing-aa-v5`) removida para caber no teto; preservada em `sessions/README.md`. `credential_matches: 0`, redaction_gate clean.

<verbatim_residue>
- `0fb1c13`
- `5e98bf1`
- `cmake --workflow --preset desktop`
- `cmake --workflow --preset web`
- `python tools/check_rules.py`
- `python tests/test_git_check.py`
</verbatim_residue>
