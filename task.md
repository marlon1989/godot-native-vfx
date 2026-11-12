---
workstream_id: blindagem-web-wasm
active_lote: lote-1-estresse-api-e-memoria-wasm
terminal_state: completed
from_agent: coordinator (Antigravity)
to_agent: coordinator
updated_at: 2026-11-12
claim_policy: claim
last_commit: 8af9b0c
---

# Active Workstream Baton (`task.md` — Breakpoint 4)

<handoff_baton workstream="blindagem-web-wasm" active_lote="lote-1-estresse-api-e-memoria-wasm" terminal_state="completed" target_agent="coordinator">
Lote 1 concluído com sucesso: test_wasm_estresse.js implementado (216L), integrado ao CMake (preset web), 2 mutantes mortos e portões verdes (87/87 desktop, 2/2 web, 0 violações estáticas).
</handoff_baton>

## 1. Contexto e Objetivos da Workstream

- **Objetivo:** Expandir a esteira de testes WebAssembly além da paridade básica de parser (`wasm_paridade.js`), estressando o runtime compilado (`build/web/index.js` + `index.data`) com cargas repetidas, controle de tempo, mutação de parâmetros e reflexão de shaders.
- **Plano de Lotes:**
  - `Lote 1`: Suíte de estresse e ciclo de vida WASM em `tests/test_wasm_estresse.js`, integração ao `CMakeLists.txt` no preset web (2/2 testes web) e prova de mutante morto.
  - `Lote 2`: Validação headless de renderização / strip e consistência de WebGL2.

## 2. Lote Atual em Execução

- [x] `Lote 1: Estresse de API, Shaders e Memória no WASM`
  - [x] Portão inicial verde (87/87 desktop, 1/1 web, check_rules 0, git_check OK).
  - [x] Formulação da instrução para `tools/dispatch.ps1`.
  - [x] Despacho headless via `tools/dispatch.ps1` (GPT-6.1 Sol).
  - [x] Auditoria do diff e limites estruturais (216L <= 500L, funcs <= 30L, params <= 4).
  - [x] Execução dos portões desktop (87/87 PASS) e web (2/2 PASS).
  - [x] Prova de mutantes mortos (aberracao max 0.15->0.16 e heap delta +1).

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
