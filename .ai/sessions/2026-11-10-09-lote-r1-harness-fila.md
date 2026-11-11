---
abstract: "R1: harness e helpers de test_fila_painel.js e test_fila_correcoes.js extraídos para tests/harness_fila.js."
summary: "Refator puro de testes, sem mudar casos. test_fila_painel.js 493 -> 446L, test_fila_correcoes.js 384 -> 333L. Verde: 45/45 JS, desktop 82/82, web 1/1, check_rules 0."
keep_tokens: "R1, harness_fila.js, createElement, drenar"
---

# Sessão 2026-11-10-09 — Lote R1, helper de harness

- `rota: js` — Sonnet 5.5 (Medium) inline no Antigravity (2 arquivos de teste + 1 helper, spec fechada).
- Novo `tests/harness_fila.js`: `harness`, `drenar`, `esperar`, `resposta`, `efeitoJson`, `SHADER`, `FLASH`, `PAUSA_VIVA`, `ultimoCarregado`. Os dois testes só importam.
- Diferença entre os harnesses: `test_fila_correcoes.js` tinha `document.createElement` (exigido pelo P1) e `test_fila_painel.js` não. O helper usa a versão com `createElement`; o painel não o chama, então não muda de comportamento.
- Os cinco stubs de `h.ctx` (`montarPainel`, `marcarCampo`, `montarTimeline`, `abrirSecoes`, `rolarAte`) viraram um laço.
- Sem teste novo: refator puro. A prova é a contagem idêntica (27 + 18 = 45) e todos verdes.

## Portão

- [measured] `node --test tests/test_fila_painel.js tests/test_fila_correcoes.js`: 45/45, exit 0.
- [measured] `cmake --workflow --preset desktop`: 82/82, exit 0.
- [measured] `cmake --workflow --preset web`: 1/1 (`wasm_paridade`), exit 0.
- [measured] `python tools/check_rules.py`: 0 violações, 0 exceções usadas.
- [reported] Sem mutante: o lote não muda código de produção.
