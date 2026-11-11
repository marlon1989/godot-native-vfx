---
abstract: "N2: fechamento automático descarta edição viva de outro documento; uma abertura superada preserva o snapshot da mais nova."
summary: "T-N2-1 vermelho na base; T-N2-2 vermelho no mutante isolado. Verde: abertura 25/25, desktop 82/82, web 1/1, check_rules 0 violações."
keep_tokens: "N2, documentoDaViva, fecharNaFila, emAbertura, T-N2-1, T-N2-2, C3"
---

# Sessão 2026-11-10-07: lote N2, histórico × abertura

- `rota: js` — Maker Codex (GPT-6.1 Sol).
- C-N2-1: a pendência registra o documento de origem. O fechamento automático na fila só empilha para esse documento. O Desfazer explícito que supera uma abertura enquanto o painel ainda mostra `a` continua atuando no histórico de `a` (C3).
- C-N2-2: no sucesso de `abrir()`, a geração superada sai antes de limpar o histórico ou zerar `emAbertura`. A guarda já existia; o retorno antecipado a torna explícita.

## Vermelho antes da correção

- [measured] `node --test tests/test_abertura.js`: exit 1, 24 passaram e 1 falhou. T-N2-1 também falhou isolado: `AssertionError [ERR_ASSERTION]: pilha vazia durante e após abrir b`, actual `[1, 0]`, expected `[0, 0]`. A limpeza real ao concluir a abertura esconderia a entrada indevida se o teste só conferisse a pilha final.
- [measured] `node --test --test-name-pattern=T-N2-2 tests/test_abertura.js`: exit 1, 1 falhou com o mutante `if (minha === geracao) limparHistorico(); emAbertura = null;`. `AssertionError [ERR_ASSERTION]: b não apaga o snapshot de c`: actual `null`, esperado o snapshot de geração 2. Mutante revertido.

## Portão

A primeira guarda descartava a pendência também no Desfazer explícito. O primeiro desktop saiu com 81/82 (falha no C3 de `js_test_fila_painel`); o ajuste distinguiu a chamada direta do fechamento automático e preservou o teste existente.

- [measured] `node --test tests/test_abertura.js`: 25/25, exit 0.
- [measured] `cmake --workflow --preset desktop`: 82/82, exit 0.
- [measured] `cmake --workflow --preset web`: 1/1 (`wasm_paridade`), exit 0.
- [measured] `python tools/check_rules.py`: 0 violações, 0 exceções usadas, exit 0.

## Ajuste autorizado no Desfazer

- `rota: js`. `andarAgora` passa o documento e o efeito do snapshot anterior quando há uma abertura da geração atual em voo. O fechamento automático usa o documento atual. O caminho depende do alvo escolhido pelo histórico, sem inspecionar os argumentos do callback da fila.
- [measured] T-N2-3 isolado em `tests/test_fila_painel.js`: exit 1 na base, `AssertionError [ERR_ASSERTION]: o desfazer supera o abrir` (actual `b.json`, esperado `a.json`). O teste segura os dois quadros após montar o painel de `b` e confere o efeito de `a` e a seed no refazer.
- [measured] Suítes JS de abertura, painel, edição viva, histórico e fila: 79/79, exit 0. Portão após o ajuste: desktop 82/82, web 1/1 e `check_rules` com 0 violações e 0 exceções usadas, todos exit 0.
