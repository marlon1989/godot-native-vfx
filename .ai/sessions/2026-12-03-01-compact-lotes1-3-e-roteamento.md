---
type: Session
session_id: 2026-12-03-01-compact-lotes1-3-e-roteamento
title: Compact dos Lotes 1-3 (Linearizability, Graceful Degradation/Tests, Impact Frame) e Roteamento Hibrido
date: 2026-12-03
route: memoria
role: memory_compactor
consolidated_by: agent
model: Gemini 4 Hydrogen (Medium)
from_agent: compact
workstream_id: lotes-1-3-linearizability-liveness-impact-frame
terminal_state: completed
last_commit: bff31c4
commits: [e3840d4, 6fbdd50, 5ff8771, bff31c4]
abstract: "Lotes 1-3 e roteamento hibrido fechados em master (e3840d4..bff31c4): ETag/If-Match sob SAVE_LOCK + liveness UI, degradacao R16F na UI + auditoria vacuously true, vfx_capture_frames sem aliasing + paridade motor C, e Opcao 2 (3 baldes sem Argon). Portao 117/117 + 2/2."
summary: "Analise reframe gerou 3 lotes executados com /egm-review e auditoria cruzada: Lote 1 (e3840d4) fechou lost update com ETag SHA-256/If-Match sob SAVE_LOCK, recuperacao 412/404, SSE/despacharRemontagem e test_intercalacao_liveness.js; Lote 2 (6fbdd50) expos vfx_screen_warning/vfx_glow_warning em acompanharQuadro() via exibirErroRuntime() sem sobrescrever erros HTTP e endureceu tests/ contra vacuidade; Lote 3 (5ff8771, via Codex CLI gpt-6.2-astra) adicionou vfx_capture_frames e quadrosComparacao com paridade do motor C; bff31c4 removeu Argon e codificou a Opcao 2 em CLAUDE.md e model-routing.md."
keep_tokens: [e3840d4, 6fbdd50, 5ff8771, bff31c4, server/serve.py, web/abertura.js, web/app.js, web/app_entrada.js, web/painel.js, web/marco_comparacao.js, src/vfx.c, src/vfx.h, CMakeLists.txt]
cites: [_rules/model-routing.md, _rules/test-policy.md]
redaction_gate: clean [measured]
---

# Compact dos Lotes 1–3 e Roteamento Híbrido (`e3840d4`..`bff31c4`)

## 1. Lotes Entregues

- **Lote 1 — `e3840d4` (`docs/designs/lote1-linearizability-liveness.md`, `/swarm` `maker` + `checker`):**
  - `server/serve.py`: `ETag` SHA-256 em `GET`/`HEAD`/`PUT /vfx/<nome>.json`, `SAVE_LOCK` em `send_vfx_file` e `save_with_preconditions`, `PreconditionError` → `412`, `RESERVED` → `404`.
  - `web/abertura.js`, `web/app.js`, `web/app_entrada.js`: `etagSalvo`, `If-Match` / `If-None-Match: *`, recuperação `412` (`confirm` → `abrir`) e `404` no próprio `ARQUIVO`, `salvarBloqueado()` (`varianteEmVoo > 0` / `vivasEmVoo !== null`), `aoMudarEmDisco()` preservando `salvandoEmVoo > 0` e atualizando `etagSalvo`, e re-enfileiramento em `despacharRemontagem()`.
  - `tests/test_serve.py` (+3 testes, incluindo `PUT` concorrente) e `tests/test_intercalacao_liveness.js` (6 casos); portão `116/116` + `2/2` (`[measured]`).
- **Lote 2 — `6fbdd50` (`docs/designs/lote2-vacuous-graceful-degradation.md`, `/swarm` `maker-2` + `checker-2`):**
  - `web/abertura.js`, `web/app.js`, `web/painel.js`, `web/app_entrada.js`: `exibirErroRuntime()`, `dispensarAvisoRuntime()`, `sincronizarAvisoRuntime()`, `erroAtualEhRuntime`, `avisoDispensado`; `acompanharQuadro()` exibe `vfx_last_error()` pós-`vfx_post_draw()` sem sobrescrever erros HTTP/JS e respeita `#fecharErro`.
  - Auditoria `vacuously true`: `tests/test_godot_prefab.js`, `tests/test_godot_linear.js`, `tests/test_intercalacao_liveness.js` e criação de `tests/test_degradacao_ui.js` (4 casos + Red-Green-Revert); portão `117/117` + `2/2` (`[measured]`).
- **Lote 3 — `5ff8771` (`docs/designs/lote3-impact-frame-tira.md`, Codex CLI `gpt-6.2-astra` `xhigh`/`high`):**
  - `src/vfx.h`, `src/vfx.c` (`486/500` linhas), `CMakeLists.txt`: `capture_frame_list()` compartilhado, `vfx_capture_frames(csv, on_stage)` exportado em `_vfx_capture_frames`, `parse_frames_csv()` estrito com `MemAlloc`/`MemFree`.
  - `web/marco_comparacao.js`: `quadrosComparacao()` evita *aliasing* de `impact frame` na grade `12`/`8` com paridade de `trail`/`trail3d` (`start + 1`), acumulador de `particles` 2D e `particles3d` `one_shot` (`life - 1` / `start > 0`).
  - `tests/test_strip.c`, `tests/test_marco_projetil.js`: cobertura completa validada com `validarComParser()`; portão `117/117` + `2/2` (`[measured]`).
- **Roteamento — `bff31c4` (`CLAUDE.md`, `.ai/_rules/model-routing.md`):**
  - Removido `Argon` (retirado da UI do Antigravity) e codificada a **Opção 2 (Híbrido por Especialidade)** em 3 baldes: Codex CLI (`GPT-6.2 Astra`/`Sol` via `tools/dispatch.ps1`) para código/testes/auditoria, Antigravity para coordenação leve e `visual` (`Neon medium`).

## 2. Verificação `[measured]`

- Pós-`5ff8771`: `cmake --workflow --preset desktop` (`117/117` `20.36s`), `cmake --workflow --preset web` (`2/2` `1.81s`), `python tools/check_rules.py` (`0`), `python tests/test_exports.py` (`11/11`), `python tests/test_git_check.py` (`2/2`), `git diff --check` (`0`).
- Pós-`bff31c4`: `python tools/check_rules.py` (`0`), `python tests/test_git_check.py` (`2/2` `0.920s`), `git diff --check` (`0`).

<verbatim_residue>
- `bff31c4 docs(routing): remove Argon and codify hybrid swarm + dispatch.ps1 Option 2`
- `5ff8771 feat(vfx): avoid impact-frame aliasing in comparison strips`
- `6fbdd50 feat(editor): surface runtime degradation warnings and harden tests`
- `e3840d4 feat(editor): add ETag/If-Match PUT preconditions and liveness tests`
- `0c91070 docs(piloto): update editor reference to fab1933`
- `fab1933 fix(web): resolve pre-pilot impact 3d ux friction`
</verbatim_residue>
