---
type: Session
consolidated_by: agent
model: claude-haiku-5-5
workstream_id: costuras-maquinas-estado
terminal_state: ended (unanswered_question)
abstract: "Lote H em 3b3db03: restauro que falha remonta o painel (remontarPainel); checker APPROVE na rodada 1; portão medido 68/68 e 1/1."
summary: "remontarPainel() extraído de aplicar; mudarAgora e irPara o chamam quando o aplicar(true) de restauro falha, para as closures do painel (ajustar, trocar, curva, gradiente) não gravarem no objeto antigo. Testes C1–C4 em tests/test_fila_painel.js, vermelhos no HEAD. rota js: maker Haiku high, checker Sonnet high, 1 rodada."
keep_tokens: ["3b3db03", "remontarPainel", "efeitoDoPainel", "test_fila_painel.js"]
---

# Sessão 2026-11-07-07 — Lote H, restauro que falha remonta o painel

## Contexto
- Pendência do Lote G: quando a edição e o seu restauro falham, `efeito = JSON.parse(antes)` cria um objeto novo, mas `aplicar` sai antes de `montarPainel()`; as closures do painel (`web/painel.js`: `ajustar`, `trocar`, `campoFim`, `campoSeguir`, curva, gradiente) seguiam gravando no objeto antigo e as edições sumiam do `efeito`. `enviarUniform`, `duration`/`seed` e a timeline usam índice ou o global e não sofriam.

## Entrega
- `web/app.js`: `remontarPainel()` (6 linhas) extraído de `aplicar`; `mudarAgora` e `irPara` fazem `var restaurou = await aplicar(true).catch(...false)` e `if (!restaurou) remontarPainel()`.
- `tests/test_fila_painel.js`: C1 (edição estrutural + restauro falham), C2 (desfazer + restauro em 404), C3 (ajustar na camada do painel refeito entra no efeito e na pilha), C4 (`selecionada` fora da faixa fica -1).
- Roteamento: rota `js`; maker Haiku high; checker Sonnet high (um nível acima da tabela, porque o Lote G teve MEDIUM causado pela correção neste caminho); APPROVE na rodada 1.

## Evidência
- [reported] checker, app.js do HEAD: pass 20, fail 4 (C1–C4); mutante sem a remontagem em `mudarAgora` derruba C8, C1, C3, C4; em `irPara`, C9 e C2; `.catch` devolvendo true derruba 6.
- [measured] orquestrador após `3b3db03`: desktop "100% tests passed out of 68", web "100% tests passed out of 1", exit 0; check_rules "0 violações, 0 exceções usadas".

## Abertos
- LOW (checker): sem teste de "não remonta duas vezes" no restauro que dá certo (mutante incondicional passa 24/24).
- Fora da spec (maker): `novo()` não checa `aplicar(true)`; `aoMudarEmDisco` ramo `shaders/` sem `catch`.
