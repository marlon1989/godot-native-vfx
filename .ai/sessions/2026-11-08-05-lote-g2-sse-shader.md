---
consolidated_by: agent (claude-haiku-5-5, /compact)
model: claude-haiku-5-5
abstract: "Lote G2 em e88543d: aoMudarEmDisco não perde o painel nem a barra quando um shader dá 404; teste G2 em test_low_c.js; checker APPROVE rodada 1; G3 próximo."
keep_tokens: "e88543d, Lote G2, aoMudarEmDisco, 404 de shader, painel remontado, APPROVE rodada 1, 92/92, G3 pendente"
valid_from: 2026-11-08T00:00:00Z
valid_to: null
---

# Sessão: Lote G2 (SSE de shader com 404)

## Resultado
- Código: `e88543d` (só `web/app.js` e `tests/test_low_c.js`).
- Fix: em `aoMudarEmDisco` (ramo `shaders/`), `carregarShaders` ganha `.catch` que guarda `e.message`. `montarPainel` e `doisQuadros` rodam sempre; `mostrar(falhou || erroDoRuntime())`. `carregarShaders` continua lançando (T4 de `test_maquina_shaders.js` intacto).
- Teste: `G2: SSE de shader com 404 remonta o painel e mostra o erro` em `tests/test_low_c.js`. Vermelho antes do fix ("Got unwanted rejection"); verde depois.
- [measured] 92/92 nos testes JS dos módulos afetados; desktop e web exit 0; `check_rules` 0 violações.
- Checker (`checker`, sonnet high): APPROVE, sem HIGH nem MEDIUM. Rodada 1.

## Pendências (LOW do checker, fora deste lote)
- Sem teste no nível de `aoMudarEmDisco` para a recarga superada com 404 (o código está correto; só T5 cobre a superada).
- O critério 2 é fraco: com um shader só, `h.shaders == []` vale mesmo sem o fix. Cobrir com duas camadas (a primeira 200, a segunda 404).
- Corrida pré-existente: uma chamada superada que termina depois pode apagar a mensagem de 404 da chamada nova.
- `abrir` superada (`app.js:47`) continua herdando o throw: G4/G5.

## Próximo
- Lote G3 (`deslocar`/`remover` mudam `selecionada` antes). Spec ainda não escrita.
