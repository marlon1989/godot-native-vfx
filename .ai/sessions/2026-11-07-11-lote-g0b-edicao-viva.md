# Lote G0b: máquina MV (edição viva) para web/edicao_viva.js

abstract: Lote G0b em 8120cb2: pendente, fechamento, PAUSA, antesDaEdicaoViva e fecharEdicaoViva movidos de app.js; C1 de caracterização (3 testes) verde no HEAD; checker APPROVE na rodada 1; portão desktop 70/70 e web 1/1.
summary: Extração pura da máquina MV. C1 `tests/test_edicao_viva.js` escrito antes e verde no HEAD (3 testes). C2 move as funções para `web/edicao_viva.js` (script clássico, `var`), carregado antes de `app.js` em `web/shell.html`; harnesses vm ganham `edicao_viva.js`. Checker (Sonnet high, rota js) APPROVE na rodada 1; três LOW de comentário corrigidos; um LOW de acoplamento (limparHistorico muta globais de MV) deixado de fora da spec. Medido: desktop 70/70 exit 0, web 1/1 exit 0, check_rules 0; MV 61/61 com VFX_PARSE_CHECK. Commit 8120cb2.
consolidated_by: agent (claude-haiku-5-5, /compact)
model: claude-haiku-5-5

## Resultados [measured]
- COMMIT: 8120cb2 (Lote G0b); FILES: web/edicao_viva.js, web/app.js, web/shell.html, tests/test_edicao_viva.js, tests/test_fila_painel.js, tests/test_low_c.js
- RESULT (medido pelo orquestrador, antes dos ajustes de comentário): `cmake --workflow --preset desktop` exit=0, "100% tests passed out of 70"; `cmake --workflow --preset web` exit=0, "100% tests passed out of 1"; `python tools/check_rules.py`: "0 violações, 0 exceções usadas".
- RESULT (após os ajustes de comentário, medido): `VFX_PARSE_CHECK=build/desktop/parse_check.exe node --test tests/test_edicao_viva.js tests/test_fila_painel.js tests/test_low_c.js`: "ℹ tests 61, ℹ pass 61, ℹ fail 0".
- SEM VFX_PARSE_CHECK: dois testes de `test_low_c.js` falham ("end digitado grava número..." e "follow: desmarcar grava false..."); é o comportamento já documentado, o binário é obrigatório.
- MUTANTE (medido): retirar `clearTimeout(fechamento)` de `limparHistorico` não derruba nenhum teste. Equivalente observável: `antesDaEdicaoViva` já cancela o timer antigo e o timer sozinho com `pendente` nulo não faz nada. Por isso o teste de limpeza foi reescrito para o comportamento observável.
- HASH C1 (`tests/test_edicao_viva.js`): 2cfb594e… antes da inclusão de `edicao_viva.js` na lista do harness; 50cdfa35… depois dela; 979620d8… após o ajuste do comentário de cabeçalho (estado final, commit 8120cb2).

## Checker [reported]
- Subagente `checker` (sonnet, effort high, rota js): APPROVE na rodada 1. Verificou: só movimento; ordem de carga; nenhuma referência órfã (CMake copia `web/*.js` por GLOB); diff de tests/ só a lista do harness.
- LOW corrigidos: comentários que diziam "em app.js" (test_edicao_viva.js:1, test_fila_painel.js:15); cabeçalho de edicao_viva.js passou a citar painel.js como chamador de antesDaEdicaoViva.
- LOW deixado (fora da spec): `limparHistorico` (app.js) muta `fechamento` e `pendente` por globais `var` de outro arquivo; seria mais limpo um reset exposto por edicao_viva.js.

## Observações
- `git` avisou CRLF no working copy para os arquivos commitados; não investigado (política de fim de linha do repo não verificada neste lote).
- Não verificado no navegador real.
- Rota: C1 oraculo (Opus high previsto), C2 js (Haiku high), checker Sonnet high. Os modelos de C1 não foram medidos porque o C1 foi escrito por esta sessão, não por subagente.
