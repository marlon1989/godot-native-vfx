---
type: Session
title: Compact Otimização do Portão de Testes (Lotes 1 e 2)
consolidated_by: agent
model: gemini-4-neon-medium
date: 2026-11-22
commits: [70b8278, a80b9a9]
workstream_id: otimizacao-portao-testes
terminal_state: completed
redaction_gate: "clean [measured] (python regex scan em 5 arquivos: 0 hits)"
abstract: "Otimização do portão CMake/CTest (70b8278..a80b9a9): paralelismo 8/2 jobs + COST + glReadPixels + reload split + baseline6g + serve_watcher, reduzindo ~150,9s -> 26,51s (5,7x) com 111/111 + 2/2 [measured]."
summary: "Lote 1 (70b8278) habilitou execution.jobs (8 desktop / 2 web) em CMakePresets.json e COST em CMakeLists.txt (142,21s -> 21,50s desktop). Lote 2 (a80b9a9) otimizou serve_watcher (poll_interval=0.01), medir_{projectile,sparks}_runtime (glReadPixels), baseline6g (reuso RenderTexture2D) e split reload_curto/reload_longo (--antes 5|30), fechando o workflow total em 26,51s (111/111 + 2/2). Sharding em run_paridade.py foi descartado por contenção OpenGL."
keep_tokens:
  - 70b8278
  - a80b9a9
  - CMakePresets.json
  - CMakeLists.txt
  - reload_curto
  - reload_longo
  - poll_interval
  - glReadPixels
---

# Compact Otimização do Portão de Testes (2026-11-22-04)

## 1. Resumo Consolidado

- **Lote 1 (`70b8278`, `rota: cmake`, inline `Gemini 4 Neon Medium`):** paralelismo no CTest (`"execution": { "jobs": 8 }` desktop e `"jobs": 2` web em `CMakePresets.json`) + escalonamento `PROPERTIES COST` em `CMakeLists.txt` para disparar testes pesados no início da fila. Portão completo caiu de `~150,9s` (serial `-j 1`) para `26,96s` (`21,50s` desktop `110/110` + `1,83s` web `2/2`) `[measured]`.
- **Lote 2 (`a80b9a9`, `rota: gpu-cor`, `maker-lote2` + `checker-lote2` Read-Only `APPROVE` em `Gemini 4 Neon High` após limite de cota Codex CLI até 23:24):**
  - `tests/test_serve.py`: `kwargs={"poll_interval": 0.01}` no `serve_forever` (`6,75s` → `1,26s` isolado / `1,70s` paralelo) `[measured]`.
  - `tools/godot_ref/medir_projectile_runtime.c` e `tools/godot_ref/medir_sparks_runtime.c`: `glReadPixels` em buffer estático `Color pixels[WIDTH * HEIGHT]` + `flip_pixels()` no `dump_dir` (`projectile`: `9,74s` → `6,66s`; `sparks`: `5,08s` → `3,40s` isolados) `[measured]`.
  - `tests/test_baseline6g.c`: reuso de um único `RenderTexture2D rt` no `main()` (`8,73s` → `4,69s` isolado) `[measured]`.
  - `tests/test_reload.c` + `CMakeLists.txt`: CLI opcional `--antes 5|30` e registro paralelo `reload_curto` (`3,33s` isolado / `6,83s` paralelo) + `reload_longo` (`6,17s` isolado / `12,47s` paralelo), preservando 100% da cobertura e sem args íntegro `[measured]`.
- **Supersessão de experimento (`--shards` em `tests/run_paridade.py`):** testado com `--shards 4` (`impact_late` caiu para `3,63s` isolado), mas degradou o portão cheio (`24,79s` sem `PROCESSORS`, `23,12s` com `PROCESSORS`) por multiplicar inicializações de contexto OpenGL e elevar `run_paridade` para `7,37s`; revertido antes da auditoria final `[measured]`.

## 2. Verificação Final (`[measured]`)

- `cmake --workflow --preset desktop`: `22,32s` total (`Total Test time (real) = 20.60 sec`, `100% tests passed out of 111`, `rc=0`).
- `cmake --workflow --preset web`: `4,19s` total (`Total Test time (real) = 2.10 sec`, `100% tests passed out of 2`, `rc=0`).
- Workflow combinado: **`26,51s`** (vs `~150,9s` serial, **5,7× mais rápido**; testes puros `22,70s` vs `147,35s`, **6,5×**).
- `python tools/check_rules.py --explain`: `0 violações, 0 exceções usadas` (`rc=0`).
- `python tests/test_git_check.py`: `Ran 2 tests in 0.379s OK` (`rc=0`).

## 3. Resíduo Literal (`<verbatim_residue>`)

```text
70b8278 perf(cmake): paralelizar ctest (8/2 jobs) e priorizar testes pesados por COST
a80b9a9 perf(tests): acelerar caminho critico (glReadPixels, reload_curto/longo, baseline6g, serve_watcher)
CMakePresets.json
CMakeLists.txt
tests/test_serve.py
tests/test_baseline6g.c
tests/test_reload.c
tools/godot_ref/medir_projectile_runtime.c
tools/godot_ref/medir_sparks_runtime.c
Total Test time (real) = 20.60 sec (111/111 desktop) | Total Test time (real) = 2.10 sec (2/2 web)
```
