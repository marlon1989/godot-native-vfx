---
workstream_id: blindagem-web-wasm
active_lote: null
terminal_state: completed
from_agent: coordinator (Antigravity)
to_agent: coordinator
updated_at: 2026-11-12
claim_policy: offer_not_claim
last_commit: e4431c7
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="blindagem-web-wasm" active_lote="null" terminal_state="completed" target_agent="coordinator">
Workstream blindagem-web-wasm concluída com sucesso (Lotes 1 e 2):
- Lote 1 (`8af9b0c`): Suíte de estresse WASM (test_wasm_estresse.js, 216L), 100 ciclos com heap estável (22.675.456 bytes), 2 mutantes mortos, preset web 2/2 PASS.
- Lote 2: Auditoria E2E no Chromium/WebGL2 detectou e corrigiu ausência de estilos CSS para particles3d e trail3d em web/shell.html; invariante sincronizado com src/vfx_json.c adicionado em tests/test_exports.py; suíte tests/test_palco_tira.js criada (17 mutantes mortos).
Portões finais: desktop 88/88 PASS, web 2/2 PASS, check_rules 0 violações, git_check OK.
</handoff_baton>

## 1. Contexto e Objetivos da Workstream

- **Objetivo:** Expandir a esteira de testes WebAssembly além da paridade básica de parser (`wasm_paridade.js`), estressando o runtime compilado (`build/web/index.js` + `index.data`), auditando o editor WebGL2 real e blindando as costuras DOM/WASM.
- **Plano de Lotes:**
  - `Lote 1` [CONCLUÍDO - `8af9b0c`]: Suíte de estresse e ciclo de vida WASM em `tests/test_wasm_estresse.js` (2/2 testes web, 2 mutantes mortos).
  - `Lote 2` [CONCLUÍDO]: Correção visual CSS para `particles3d`/`trail3d` em `web/shell.html`, invariante em `tests/test_exports.py` sincronizado com `src/vfx_json.c` e suíte `tests/test_palco_tira.js` (17 mutantes mortos).

## 2. Lotes Concluídos na Workstream

- [x] `Lote 1: Estresse de API, Shaders e Memória no WASM` (`8af9b0c`)
  - [x] `tests/test_wasm_estresse.js` (216L) integrado ao CMake (`if(EMSCRIPTEN)`).
  - [x] 2 mutantes mortos e heap estável em 100 ciclos.
- [x] `Lote 2: Blindagem de Palco/Tira e Correção Visual CSS 3D`
  - [x] Auditoria E2E no navegador real (`http://127.0.0.1:8765/`) com captura de tira PNG (`5120x160` e `7111x160`).
  - [x] Correção de `particles3d` e `trail3d` em `web/shell.html` e revalidação visual E2E no navegador.
  - [x] Invariante CSS sincronizado com `src/vfx_json.c` em `tests/test_exports.py` e suíte `tests/test_palco_tira.js` (17 mutantes mortos).
  - [x] Portões verdes: desktop 88/88 PASS, web 2/2 PASS, 0 violações estáticas.

## 3. Portão e Regras

- Portão: `ctest --test-dir build/desktop --output-on-failure`, `ctest --test-dir build/web --output-on-failure` e `python tools/check_rules.py`.
- Limites: arquivos $\le 500$L, funções $\le 30$L, parâmetros $\le 4$.
- Anti-Burn: Triunvirato headless via `tools/dispatch.ps1`.

## 4. Verbatim Residue

<verbatim_residue>
- `ctest --test-dir build/desktop --output-on-failure`
- `ctest --test-dir build/web --output-on-failure`
- `python tools/check_rules.py`
- `python tests/test_git_check.py`
- `tests/wasm_paridade.js`
- `tests/test_wasm_estresse.js`
- `8af9b0c`
</verbatim_residue>
