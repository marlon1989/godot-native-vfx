---
abstract: "P1: sliders e uniforms descartam eventos de controles defasados durante edição estrutural em voo."
summary: "T-P1-1 a T-P1-3 falham na base e com seus mutantes isolados. Verde: fila 18/18, painel 27/27, desktop 82/82, web 1/1, check_rules 0 violações."
keep_tokens: "P1, ajustar, controleUniform, enviarUniform, T-P1-1, T-P1-2, T-P1-3, ac2b090"
---

# Sessão 2026-11-10-08 — Lote P1, painel defasado

- `rota: js` — Maker Codex (GPT-6.1 Sol), base `ac2b090`.
- C-P1-1: `ajustar` valida a faixa do índice e a identidade da camada antes de chamar o runtime. O slider da camada removida não cria pendência nem reaparece no restauro.
- C-P1-2: os controles de uniform capturam a camada e o nome do shader ao serem montados. `enviarUniform` valida índice, camada e shader antes de escrever. Chamadas diretas de três argumentos continuam aceitas com índice válido.
- C-P1-3: os três casos acionam controles reais em `tests/test_fila_correcoes.js` (384 linhas). `tests/test_fila_painel.js` permaneceu em 493 linhas, com diff vazio em relação a `ac2b090`.

## Vermelho antes da correção

[measured] `node --test tests/test_fila_correcoes.js` saiu com código 1 (15 passaram, 3 falharam). Todos acusaram uma chamada indevida ao runtime (actual 1, expected 0).

- T-P1-1 — `AssertionError [ERR_ASSERTION]: o slider defasado não escreve no runtime`.
- T-P1-2 — `AssertionError [ERR_ASSERTION]: o seletor defasado não escreve no runtime`.
- T-P1-3 — `AssertionError [ERR_ASSERTION]: o uniform do shader antigo não chega ao runtime`.

[measured] Os três casos falharam isoladamente com seus mutantes e código 1. T-P1-1 removeu a guarda do parâmetro. T-P1-2 removeu só a comparação de identidade no uniform. T-P1-3 removeu só a comparação de shader no uniform. Os mutantes foram revertidos antes do portão.

## Portão

- [measured] `node --test tests/test_fila_correcoes.js` — 18/18, exit 0.
- [measured] `node --test tests/test_fila_painel.js` — 27/27, exit 0.
- [measured] `cmake --workflow --preset desktop` — 82/82, exit 0.
- [measured] `cmake --workflow --preset web` — 1/1 (`wasm_paridade`), exit 0.
- [measured] `python tools/check_rules.py` — 0 violações, 0 exceções usadas, exit 0.
