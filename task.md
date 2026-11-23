---
workstream_id: otimizacao-portao-testes
active_lote: null
terminal_state: completed
from_agent: compact (Gemini)
to_agent: coordinator
updated_at: 2026-11-22
claim_policy: offer_not_claim
last_commit: a80b9a9
---

# Bastão da Sessão (`task.md` — Breakpoint 4)

<handoff_baton workstream="otimizacao-portao-testes" active_lote="null" terminal_state="completed" target_agent="coordinator">
Otimização do portão de testes concluída em dois lotes (`70b8278`..`a80b9a9`): CTest paralelo (`8` jobs desktop / `2` web) com escalonamento `COST`, `poll_interval=0.01` em `test_serve.py`, `glReadPixels` nos medidores `projectile`/`sparks`, reuso de `RenderTexture2D` em `test_baseline6g.c` e split `reload_curto`/`reload_longo` (`--antes 5|30`). Workflow completo caiu de `~150,9s` para `26,51s` (`5,7×`): `111/111` desktop (`20,60s` ctest / `22,32s` workflow), `2/2` web (`2,10s` ctest / `4,19s` workflow), `check_rules: 0`, `test_git_check: 2/2 OK` `[measured]`.
</handoff_baton>

## 1. Estado Terminal & Conquistas Reais

- [x] **Lote 1 (`70b8278`):** `"execution": { "jobs": 8 }` (desktop) e `"jobs": 2` (web) em `CMakePresets.json` + `PROPERTIES COST` em `CMakeLists.txt` (`142,21s` → `21,50s` desktop, `5,54s` → `1,83s` web) `[measured]` — `.ai/sessions/2026-11-22-04-compact-otimizacao-portao-testes.md`.
- [x] **Lote 2 (`a80b9a9`):** `test_serve.py` (`poll_interval=0.01`), `medir_{projectile,sparks}_runtime.c` (`glReadPixels`), `test_baseline6g.c` (reuso `RenderTexture2D`), `test_reload.c` + `CMakeLists.txt` (`reload_curto`/`reload_longo`), auditoria Read-Only `checker-lote2` (`Gemini 4 Neon High`, `APPROVE`), sharding `run_paridade.py` descartado por contenção OpenGL `[measured]` — `.ai/sessions/2026-11-22-04-compact-otimizacao-portao-testes.md`.

## 2. Próximos Passos & Instruções Condicionais

- **Regra condicional (usuário, 2026-11-18):** *"Para subir o neon pro high, em tarefas em c e shaders."*
- **Status do backlog:** Portão otimizado (`26,51s`, gargalo remanescente é fila única de GPU); `0` dívidas `DESC-*` abertas; pronto para próxima feature ou `/reflect` periódico.

<verbatim_residue>
- `a80b9a9` perf(tests): acelerar caminho critico (glReadPixels, reload_curto/longo, baseline6g, serve_watcher)
- `70b8278` perf(cmake): paralelizar ctest (8/2 jobs) e priorizar testes pesados por COST
- `cmake --workflow --preset desktop` (`100% tests passed out of 111`, `Total Test time (real) = 20.60 sec`, workflow `22,32s`)
- `cmake --workflow --preset web` (`100% tests passed out of 2`, `Total Test time (real) = 2.10 sec`, workflow `4,19s`)
- `python tools/check_rules.py --explain` (`0 violações, 0 exceções usadas`) | `python tests/test_git_check.py` (`Ran 2 tests in 0.379s OK`)
</verbatim_residue>
