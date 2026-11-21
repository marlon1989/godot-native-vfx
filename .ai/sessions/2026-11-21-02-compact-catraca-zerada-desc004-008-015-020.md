---
type: Session
session_id: 2026-11-21-02-compact-catraca-zerada-desc004-008-015-020
date: 2026-11-21
route: memoria
role: memory_compactor
consolidated_by: agent
model: gemini-4-neon (high)
from_agent: compact (Gemini)
workstream_id: catraca-zerada-desc004-008-015-020-v020
terminal_state: completed
last_commit: facce23
abstract: "RelWithDebInfo (-O2) + VFS PNG em AoE (1bfdea1, 40a3ec5), LRU shaders DESC-004 (ad6aaef), scroll/dewiggle 3D DESC-008 (1d06934), catraca 0 comentários (c913171, 3738692) e importador DESC-015/020 (facce23)."
summary: "Preset -O2 (1bfdea1) + VFS PNG em AoE (40a3ec5, 12 com.); LRU+pinning em shaders (DESC-004, ad6aaef, Astra+7 mut.); 3º lote C/H zerado (c913171, 342 com., DESC-024..025); dewiggle projetivo UV/rampa + scroll double em __vfx_trail_lin (DESC-008, 1d06934, Astra+7 mut.); 4º lote JS/PY zerado (3738692, 526 com., baseline={}); DESC-015/020 (facce23, 4 mut.; 104/104+2/2)."
keep_tokens:
  - 1bfdea1
  - 40a3ec5
  - ad6aaef
  - c913171
  - 1d06934
  - 3738692
  - facce23
  - CMakePresets.json
  - src/vfx_shader.h
  - src/vfx_shader.c
  - src/vfx_trail3d.h
  - src/vfx_trail3d.c
  - src/vfx_3d.c
  - web/godot_prefab.js
  - web/godot_import.js
  - tests/test_shader_evict.c
  - tests/test_trail3d_dewiggle.c
  - tests/test_comparar_aoe.py
  - .vfx-comment-baseline.json
  - .ai/decisions/0004-runtime-c99-core.md
  - .ai/decisions/0005-pipeline-3d-e-parser-json.md
  - .ai/decisions/0006-editor-web-importador-godot-servidor-shaders.md
  - .ai/tasks/issues-desculpas.md
cites:
  - _rules/coding-standards.md
  - _rules/test-policy.md
  - _rules/teto-do-bastao-ed185fde.md
  - decisions/0004-runtime-c99-core.md
  - decisions/0005-pipeline-3d-e-parser-json.md
  - decisions/0006-editor-web-importador-godot-servidor-shaders.md
  - tasks/issues-desculpas.md
cited_by: []
redaction_gate: clean [measured]
---

# Sessão 2026-11-21: Catraca Zerada (`{}`), `RelWithDebInfo` e `DESC-004`/`008`/`015`/`020` (`1bfdea1`..`facce23`)

## 1. Resumo Executivo (Milestone Supersession Applied)

- **`RelWithDebInfo` `-O2` & `test_comparar_aoe.py` (`1bfdea1`, `40a3ec5`):** [measured] Preset desktop em `CMakePresets.json` trocado para `-O2 -g -DNDEBUG` (corrigidos `on_log` em `src/vfx_shader.c` e `check_sem_duplicatas` em `tests/test_shader_header.c` para GCC 16.2 `-Werror=format-truncation`/`stringop-truncation`), cortando desktop CTest de `213,99s` → `106,34s` (`102/102` + `2/2`). Em `tests/test_comparar_aoe.py`, VFS PNG em memória + `DiscoRealTest` (96 PNGs reais) reduziram `21,63s` → `2,39s` CTest (`1,777s` isolado), zeraram `12` comentários com `3` mutantes mortos.
- **Evicção LRU + pinning de shaders (`ad6aaef` — `DESC-004` resolvida):** [measured] `src/vfx_shader.{h,c}`, `src/vfx.{h,c}`, `src/main.c`, `web/carga_shaders.js` e `web/app.js` passaram a evictar slots de usuário LRU protegendo `"__*"` e efeito ativo (`SHADER`/`SCREEN`/`PARTICLES3D`), validando `@range`/`@color` antes de evictar e recarregando via `vfx_shader_missing` + `reinstalarPendentes()` em trocas `32/32`. Auditoria Read-Only `GPT-6.2 Astra xhigh` apontou `BLOCK` (`4 Alta`, `2 Média`: aliasing UAF, meta pré-evicção, revisita web/desktop, `32/32` web e complexidade ciclomática), todos corrigidos; `7` mutantes mortos (`tests/test_shader_evict.c`, `tests/test_maquina_shaders.js`, `tests/test_wasm_estresse.js`); ADR `0004` atualizado.
- **3º Lote `/delete-comment` (`c913171` — 22 C/H em `tests/`):** [measured] 2 workers `GPT-6.2 Sol high` removeram `342` comentários (`-393L`), registraram `DESC-024..025`, atualizaram ADRs `0004`/`0005` e zeraram todos os `.c`/`.h` em `.vfx-comment-baseline.json` (`103/103` `124,87s` + `2/2` `2,82s`).
- **Rastro 3D `scroll` global + `dewiggle` projetivo (`1d06934` — `DESC-008` resolvida):** [measured] `vfx_shader_set_vs` + `vsrc` em `src/vfx_shader.{h,c}`, `VfxTrailView.frame` global em `src/vfx_3d.c` e `TRAIL_LIN_VS` + `TRAIL_LIN_SRC` em `"__vfx_trail_lin"` (mantendo `7` slots internos) entregando `rlNormal3f(w, 0, 0)` com `dewiggle` projetivo para UV e `color_ramp` RGBA (`fragScale != 0.0`), `scroll_phase` via `posmod` em `double` (`u_uv_offset`), ramo direto `srgb` sem HDR e reset `rlNormal3f(0,0,0)` pós-strip. Auditoria Read-Only `GPT-6.2 Astra xhigh` apontou `BLOCK` (`2 Alta`, `5 Média`, `2 Baixa`), corrigidos inline com suíte isolada `tests/test_trail3d_dewiggle.c` (`7` mutantes `M1`–`M6b` mortos), prova algébrica do billboard `basis[1] × tangent != 0` e residuais explícitos (`flags = 46`/`clip_overlaps`, `fixed_fps = 75 -> 60 Hz`, ramo paralelo) na ADR `0005` (`104/104` `94,59s` + `2/2` `2,83s`).
- **4º Lote `/delete-comment` & Catraca `{}` (`3738692` — 29 JS/PY):** [measured] 3 workers paralelos `GPT-6.2 Sol high` removeram todos os `526` comentários restantes (`335` Tautologia, `23` Desatualizado, `9` Desculpa → `DESC-026..027`, `159` Decisões → ADR `0006` sec. 9, `-233L` nos testes), zerando `.vfx-comment-baseline.json` para `{}` (`0` arquivos / `0` comentários; `104/104` `82,03s` + `2/2` `2,76s`).
- **Importador Godot `DESC-015` e `DESC-020` (`facce23`):** [measured] `GodotPrefab.importarSub` + `transformDaInstancia` herdam `raiz.props.transform` quando a instância omite `transform` (e sobrescrevem quando explícito, sem dupla leitura) e `turbulencia(pm)` falha alto em `turbulence_initial_displacement_min/max != 0` quando `turbulence_enabled === true`; `4` mutantes (`M1`–`M4`) mortos (`tests/test_godot_import.js`, `tests/test_godot_prefab.js`), ADRs `0005`/`0006` atualizadas (`104/104` `80,38s` + `2/2` `2,80s`).
- **Saldos finais:** `.vfx-comment-baseline.json` = `{}` (`0` arqs / `0` comentários); `.ai/tasks/issues-desculpas.md` = `9` resolvidas / `18` abertas de `27` (`0` altas, `5` médias: `DESC-010`, `013`, `014`, `016`, `018`; `13` baixas).

## 2. Verbatim Residue

- `1bfdea1` build(cmake): usar RelWithDebInfo no preset desktop (-O2)
- `40a3ec5` perf(tests): acelerar test_comparar_aoe com VFS PNG em memoria e zerar comentarios
- `ad6aaef` fix(shader): eviccao LRU com pinning na tabela de shaders (DESC-004)
- `c913171` refactor(tests): zerar comentarios nos 22 C/H restantes (3o lote)
- `1d06934` fix(trail3d): fase global de scroll e dewiggle projetivo (DESC-008)
- `3738692` refactor(tests): zerar comentarios nos 29 arquivos JS/PY restantes (4o lote)
- `facce23` fix(godot): heranca de transform da raiz e erro em turbulence_initial_displacement (DESC-015, DESC-020)
- Portão final em `facce23` [measured]: `cmake --workflow --preset desktop` (`100% tests passed out of 104`, `80.38 sec`), `cmake --workflow --preset web` (`100% tests passed out of 2`, `2.80 sec`), `python tools/check_rules.py --explain` (`0 violações, 0 exceções usadas`), `python tests/test_git_check.py` (`Ran 2 tests in 0.379s OK`).
- Instrução condicional verbatim (herdada): "Para subir o neon pro high, em tarefas em c e shaders."
- `redaction_gate`: clean [measured].
