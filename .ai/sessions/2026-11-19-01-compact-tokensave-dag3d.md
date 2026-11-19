---
type: Session
session_id: 2026-11-19-01-compact-tokensave-dag3d
date: 2026-11-19
route: memoria
role: memory_compactor
consolidated_by: agent
model: gemini-4-hydrogen (high)
from_agent: compact (Gemini)
workstream_id: higiene-tokensave-e-dag3d-v020
terminal_state: completed
last_commit: d83edae
abstract: "Higiene do TokenSave/remoção de graphify-out (0374187) e Lote 1 DAG 3D com extração de vfx_tex3d e fim do estado global linear_mode (d83edae, 100/100 desktop + 2/2 web)."
summary: "Removido graphify-out (16,4 MB), configurado .tokensave/config.json + queryignore (0 findings no verify) e travada regra em .ai/_rules/tokensave-usage.md (0374187). Auditoria identificou ciclo 3D; Lote 1 (Astra xhigh -> Neon high) extraiu vfx_tex3d.{h,c} preservando vfx_texture_linear.c (1 1 numstat), eliminou linear_mode global, matou M1/M2 e fechou portão 100/100 desktop + 2/2 web (d83edae)."
keep_tokens:
  - 0374187
  - d83edae
  - .ai/_rules/tokensave-usage.md
  - src/vfx_tex3d.h
  - src/vfx_tex3d.c
  - src/vfx_3d.c
  - src/vfx_material3d.c
  - src/vfx_trail3d.c
  - src/vfx_texture_linear.c
  - tests/test_3d_sem_estado_global.c
cites:
  - _rules/tokensave-usage.md
  - _rules/model-routing.md
  - _rules/coding-standards.md
  - _rules/test-policy.md
cited_by: []
redaction_gate: clean [measured]
---

# Sessão 2026-11-19: Higiene do TokenSave e Desacoplamento DAG 3D (`d83edae`)

## 1. Resumo Executivo (Milestone Supersession Applied)

- **Higiene de indexadores (`0374187`):** [measured] Diretório `graphify-out/` (`16,4 MB`, 92 commits defasado) removido do disco (mantida entrada em `.gitignore`). `.tokensave/config.json` passou a excluir `third_party/**`, `shaders/*.fs` (eram parseados como `F#`), `sprites/**`, `tests/fixtures/**`, `tools/godot_ref/**` e `.ai/**`; `.tokensave/queryignore` suprime `tests/**`, `tools/godot_ref/**`, `*.md` e `*.json` em `search`/`context`. Reconstrução via `tokensave init --no-git-hook --cpu-usage balanced` zerou `238` `ORPHAN_AMBIGUOUS_CALL` + `20` `SOURCE_STALE` (`verify --json`: `0` findings em `176` arquivos). Registradas proibições (`area="memory"`, `str_replace`, workers headless e `health`/`dead_code` via MCP `graph_root` por erro SQLite `read_only`, além de `test_risk` por timeout 3m) em `.ai/_rules/tokensave-usage.md` e `.ai/index.md` (`0374187`).
- **Desacoplamento DAG 3D — Lote 1 (`d83edae`):** [measured] `tokensave_circular` e leitura direta apontaram ciclo de 3 vias (`vfx_3d.c` ↔ `vfx_material3d.c` ↔ `vfx_trail3d.c`) causado pelo cache de texturas no orquestrador (`vfx_3d.c`) e pelo global implícito `static int linear_mode` (`vfx_material3d.c`). Executado na `rota: gpu-cor / critico` com `@maker` `GPT-6.2 Astra (xhigh)` e `@checker` cruzado `Gemini 4 Neon (high)` (1 turno Read-Only):
  - Extraídos cache 3D + `vfx_3d_white()` + `vfx_3d_free_textures()` para `src/vfx_tex3d.{h,c}` (`18L`/`113L`), preservando `src/vfx_texture_linear.c` separado (`+1/-1`, `git blame` intacto).
  - Eliminado `linear_mode` global via `VfxMat3dCtx` (`vfx_mat3d_begin`, `3` params) e `vfx_trail3d_draw(const VfxTrailView *v, int linear)` (`2` params), mantendo `VfxTrailView` intacto.
  - `@checker` retornou `APPROVE` com 2 achados `LOW` em `tests/test_3d_sem_estado_global.c` (`vfx_seek(0)` pós-`vfx_load_json` e `return SKIP_CODE;`), aplicados inline com normalização CRLF e revalidação integral do portão antes do commit `d83edae`.
  - Pós-lote: `tokensave_circular` caiu de `4` para `3` ciclos (ciclo 3D eliminado); `tokensave tool health` subiu `quality_signal` de `8394` para `8437` (`acyclicity: 0.814`, `56` arestas em ciclos).
- **Pendências fora do repo (ambiente local do usuário):** `43` projetos temporários obsoletos em `global.db` (`tokensave doctor` interativo) e `upload_enabled = true` em `~/.tokensave/config.toml` mantidos sem alteração automática.

## 2. Verbatim Residue

- `0374187` docs(rules): registrar uso cirurgico e vetos do tokensave
- `d83edae` refactor(3d): extrair vfx_tex3d e eliminar estado global linear_mode
- Mutantes mortos isoladamente em `ctest --test-dir build/desktop -R "^3d_sem_estado_global$"`:
  - M1 (`linear=1` forçado em `vfx_trail3d_draw`): `FAIL T-3D-01 fita sRGB: esperado (128,128,128), obtido (55,55,55)` (`exit 8`).
  - M2 (`linear=0` forçado em `vfx_3d_trail_texture`): `FAIL T-3D-02 variantes sRGB e linear: ids 3/3, formatos 7/7` (`exit 8`).
- Portão final em `d83edae` [measured]: `cmake --workflow --preset desktop` (`100/100 Passed`, `338.88 sec`, `exit 0`), `cmake --workflow --preset web` (`2/2 Passed`, `2.49 sec`, `exit 0`), `python tools/check_rules.py` (`0 violações, 0 exceções usadas`), `python tests/test_git_check.py` (`Ran 2 tests in 0.762s OK`), `tokensave sync` (`504ms`) + `tokensave verify --json` (`checked_files: 179, findings: 0`).
- Instrução condicional verbatim (herdada): "Para subir o neon pro high, em tarefas em c e shaders."
- `redaction_gate`: clean [measured] (`gitleaks` indisponível; `rg` nos 5 arquivos consolidados retornou apenas falso positivo nominal `aim_` em `task.md:8` `claim_policy: offer_not_claim`, 0 segredos reais).
