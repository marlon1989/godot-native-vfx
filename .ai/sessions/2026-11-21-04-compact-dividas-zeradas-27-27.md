---
type: Session
session_id: 2026-11-21-04-compact-dividas-zeradas-27-27
date: 2026-11-21
route: memoria
role: memory_compactor
consolidated_by: agent
model: gemini-4-hydrogen (medium)
from_agent: compact (Gemini)
workstream_id: desc-zeradas-27-27-v020
terminal_state: completed
last_commit: bc286ed
abstract: "Quitação das 16 dívidas abertas (1c2cdff, 4ba9346): DESC-003, 009..012, 016..019, 021..027. Zero débitos em issues-desculpas.md (27/27) e portão 105/105 + 2/2 verde."
summary: "Lotes A-E (Astra/Sol até limite OpenAI, failover Gemini 4 Neon High/Medium) + auditoria Neon High (3 fixes aplicados): vfx_shutdown, layer_line O(N), compile síncrono sem doisQuadros, active:false (!cerr[0]), slider dinâmico, voo OBB, turbulência 4D TIME sem RNG extra e testes C/JS. Portão: 105/105 (90,18s) + 2/2 (2,59s) + check_rules 0 + git_check 2/2."
keep_tokens:
  - 1c2cdff
  - 4ba9346
  - src/vfx_shader.c
  - src/vfx_particles3d.c
  - src/vfx_json.c
  - web/app.js
  - web/painel.js
  - web/painel_uniforms.js
  - web/godot_prefab.js
  - tests/test_shutdown.c
  - tests/vm_harness.js
  - tests/test_godot_ref.c
  - tests/test_particles3d.c
  - .ai/tasks/issues-desculpas.md
cites:
  - _rules/coding-standards.md
  - _rules/test-policy.md
  - _rules/model-routing.md
  - decisions/0004-runtime-c99-core.md
  - decisions/0005-pipeline-3d-e-parser-json.md
  - decisions/0006-editor-web-importador-godot-servidor-shaders.md
  - tasks/issues-desculpas.md
cited_by: []
redaction_gate: clean [measured]
---

# Sessão 2026-11-21: Quitação Total das Dívidas (`27/27` — `1c2cdff`..`4ba9346`)

## 1. Resumo Executivo (Milestone Supersession Applied)

- **Lote A (`DESC-003`, `DESC-009`):** [measured] `vfx_shutdown()` idempotente liberando FBOs/shaders/caches (`tests/test_shutdown.c`) e `layer_line()` com scanner O(N) respeitando strings e profundidade `{`/`[` em `src/vfx_json.c`.
- **Lote B (`DESC-017`..`019`):** [measured] Confirmado `one_shot` (`particles.glsl`/`particles_storage.cpp` + 48 seeds) na ADR `0005`; removida chamada RNG extra (`q->speed_mul`, `13 -> 12` sorteios/partícula), `p[3] = tsec * speed_random` e `EmissionFrame.time = frame * DT` global (`tests/test_turbulencia3d.c`, `baseline_srgb.txt` atualizado).
- **Lote C (`DESC-010`, `011`, `012`, `016`):** [measured] `vfx_shader_compile`/`prepare` síncronos sem `doisQuadros()` em `web/app.js`; `vfx_shader_meta_for` com `s->loaded && !s->cerr[0] && s->sh.id > 0` emitindo `"active":false` filtrado em `web/painel_uniforms.js`; `expandirFaixa` em `web/painel.js`; `quadrosDeVoo` (raio × OBB com fallback `90`) em `web/godot_prefab.js`.
- **Lotes D & E (`DESC-021`..`027`):** [measured] `default_camera_3d()` em `tests/harness.h`; comparação pixel a pixel `M_RESET` em `tests/test_reload.c`; remoção de `save_pair`/`report_diff` em `tests/test_strip.c`; 4 canais `NaN` sRGB/linear em `tests/test_glow.c`; `meia_subnormal` IEEE-754 RNE em `tests/test_glow_godot.c`; `tests/vm_harness.js` + `fetchControlado` estrito + `Promise.allSettled` em `tests/test_*.js`.
- **Auditoria Cruzada (`Gemini 4 Neon High`):** [measured] Aplicados os 3 ajustes bloqueantes: `!s->cerr[0]` em `src/vfx_shader.c`, média arredondada `lround` de 4 seeds espaçadas (`100000*s+7`) em `tests/test_godot_ref.c` (documentado em `LEIAME.txt` e ADR `0005`), e `amount: 800` com `seed = 4` em `tests/test_particles3d.c`.
- **Pós-`/reflect` (`bc286ed`):** [measured] `master` limpo; regra `#7` em `CLAUDE.md`, gotcha `mudanca-rng-desloca-testes-seed-unica.md` e `evidence_count` em ADRs `0004..0006` sincronizados com `PROJECT_MEMORY.md` e `task.md`.

## 2. Verbatim Residue

- `bc286ed` docs(memory): aplicar experiencia /reflect (regra #7, gotcha RNG, evidence_count)

- `1c2cdff` fix(vfx,editor,tests): quitar todas as dividas restantes (DESC-003..027)
- `4ba9346` fix(vfx,web,tests): quitar todas as 16 dividas abertas (DESC-003, 009..012, 016..019, 021..027)
- `cmake --workflow --preset desktop` (`100% tests passed out of 105`, `90.18 sec`)
- `cmake --workflow --preset web` (`100% tests passed out of 2`, `2.59 sec`)
- `python tools/check_rules.py --explain` (`0 violações, 0 exceções usadas`)
- `python tests/test_git_check.py` (`Ran 2 tests in 0.389s`, `OK`)
- `redaction_gate`: clean [measured]
