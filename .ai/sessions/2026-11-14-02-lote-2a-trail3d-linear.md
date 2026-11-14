# Compactação 2026-11-14 — Lote 2A, linearização `trail3d` (`R-H3-02`)

---
consolidated_by: agent
model: gemini-4-hydrogen-high
terminal_state: completed
abstract: "Lote 2A (f32644b) fecha R-H3-02: use_red_as_alpha de trail3d alinhado ao source_color do Godot em linear, guarda .mips, 3 testes novos e portão 93/93 + 2/2 PASS."
summary: "R-H3-02 reavaliado contra trail_draw_pass.gdshader (conversão simples, não dupla). vfx_s2l_byte extraído em src/vfx_trail3d.c/vfx_3d.h, red_as_alpha aplica s2l em linear e load_3d pula .mips quando red=1 (catch do @checker gpt-6.1-sol xhigh). Portão final em f32644b: desktop 93/93 (348.80s), web 2/2 (2.72s), check_rules 0, test_git_check 2 OK."
keep_tokens: "f32644b, R-H3-02, trail3d, use_red_as_alpha, vfx_s2l_byte, red_as_alpha, imported_mips, TEX_TRAIL_RED_LINEAR, test_draw_trail3d, trail_draw_pass.gdshader, gate_judge_auditor"
redaction_gate: clean [measured]
---

## Proveniência e estado final

[measured] Evidências colhidas nesta sessão antes e depois da edição final, culminando no commit `f32644b` (`master`). `R-H3-02` fechado; resta apenas o item remanescente do Candidato 2 (`src/vfx_particles3d.c:253`, `q->base *= 0.70f`).

## Lote 2A (`f32644b`) — R-H3-02 (`rota: gpu-cor`, Inline-First)

- **Achado de inspeção:** `65a34a2` já havia adicionado `TEX_TRAIL_LINEAR`/`TEX_TRAIL_RED_LINEAR` e `s2l_byte` em `color_ramp`, mas `red_as_alpha` copiava `px[i].r` cru antes de `vfx_texture_linear` (que não aplica `lut[]` ao canal alfa), divergindo de `tex : source_color` em `sprites/demo/GPUTrail-main/shaders/trail_draw_pass.gdshader`.
- `src/vfx_3d.h` & `src/vfx_trail3d.c`: `s2l_byte` promovido a `vfx_s2l_byte` compartilhado.
- `src/vfx_3d.c` & `src/vfx_texture_linear.c`: `red_as_alpha(img, linear)` converte `px[i].r` via `vfx_s2l_byte` em linear; `load_3d` passa `red ? "" : file` e `imported_mips` retorna `{0}` para string vazia (evitando que `.mips` pré-assado descarte `red_as_alpha`).
- `tests/test_draw_trail3d.c`: `test_linear` ampliado com `color_ramp * texture` (`#808080 * R=128 -> ~61`); adicionados `test_linear_red_as_alpha` e `test_linear_red_ignora_mips`.
- `PLANO_VFX.md`: linhas 172 e 180 atualizadas registrando fechamento de `R-H3-02`.

| Alvo/execução | Saída |
|---|---|
| `draw_trail3d`, Red #1 (`use_red_as_alpha` em linear) | `FAIL linear use_red_as_alpha: R = 128 vira alfa s2l ≈ 0,216 (≈ 128 sobre preto após compose)` (exit 1) |
| Mutante `src/vfx_3d.c`: `TEX_TRAIL_RED_LINEAR` -> `TEX_TRAIL_LINEAR` | morto isoladamente em `draw_trail3d` (exit 1), revertido |
| `gate_judge_auditor` (`gpt-6.1-sol xhigh` read-only via `dispatch.ps1`) | `BLOCK` (Média: `.mips` descartava `red_as_alpha`) |
| `draw_trail3d`, Red #2 (`use_red_as_alpha` com `.mips`) | `FAIL linear use_red_as_alpha ignora .mips (mantem branco e alfa s2l ≈ 128)` (exit 1) |
| `draw_trail3d`, Green pós-correção | `Passed (3.07s)` |
| `cmake --workflow --preset desktop` (árvore final `f32644b`) | `100% tests passed out of 93 (348.80s)`, exit 0 |
| `cmake --workflow --preset web` (árvore final `f32644b`) | `100% tests passed out of 2 (2.72s)`, exit 0 |
| `python tools/check_rules.py` | `0 violações, 0 exceções usadas`, exit 0 |
| `python tests/test_git_check.py` | `Ran 2 tests in 1.010s OK`, exit 0 |

## Verificação da compactação

[measured] Varredura determinística de credenciais por regex Python nos arquivos de memória gravados (`credential_matches: 0`, `exit_code: 0`) e conferência do teto do bastão (`teto-do-bastao-ed185fde.md`).

<verbatim_residue>
- `f32644b`
- `src/vfx_3d.c`
- `src/vfx_3d.h`
- `src/vfx_trail3d.c`
- `src/vfx_texture_linear.c`
- `tests/test_draw_trail3d.c`
- `cmake --workflow --preset desktop`
- `cmake --workflow --preset web`
- `python tools/check_rules.py`
- `python tests/test_git_check.py`
</verbatim_residue>
