# Lote G3: deslocar/remover mudam selecionada junto com a edição

---
consolidated_by: agent
model: claude-haiku-5-5
workstream_id: costuras-maquinas-estado
commit: 6a7ca17
abstract: "Lote G3 em 6a7ca17: deslocar/remover mudam selecionada dentro da edição; mudarAgora restaura a seleção de antes; checker-critical APPROVE rodada 1; portão 74/74 e 1/1."
summary: "Lote G3 (costura: deslocar/remover gravavam selecionada antes da edição, e a guarda de efeitoDoPainel ou a falha do runtime deixavam a seleção apontando para outra camada). Correção em web/app.js (selecionada dentro da mudança) e web/fila.js (mudarAgora restaura selecionada junto com efeito). Três testes G3 em tests/test_fila_correcoes.js; dois deram Red antes da correção. C4 de tests/test_fila_painel.js voltou a exercitar o clamp de remontarPainel após o achado MEDIUM do checker-critical. Portão desktop 74/74 e web 1/1 exit 0; check_rules 0 violações. Não houve push. Pendências: G4+G5+D-item2 (próximo lote, checker-critical em high) e LOWs do G3."
keep_tokens: 900
---

## Decisões do lote
- **Critério 1:** `deslocar` e `remover` não mudam `selecionada` quando a edição não é aplicada (guarda `efeitoDoPainel` em `web/fila.js`, ou falha do runtime).
- **Critério 2:** quando a edição falha, `selecionada` volta ao valor de antes, junto com `efeito` (`mudarAgora` em `web/fila.js`).
- **Critério 3:** quando a edição dá certo, `selecionada` acompanha a camada movida ou removida.
- Não virou máquina explícita: só a costura foi corrigida (regra da workstream).

## Verificação
- [measured] `cmake --workflow --preset desktop`: 74/74, exit 0 (orquestrador, árvore final).
- [measured] `cmake --workflow --preset web`: 1/1, exit 0 (orquestrador, árvore final).
- [measured] `python tools/check_rules.py`: 0 violações, 0 exceções usadas.
- [measured] mutante temporário sem a linha `selecaoValida` em `remontarPainel`: o teste C4 falha; com a linha, 33/33 nos testes de fila.
- [reported] checker-critical (sessão de revisão): APPROVE, sem HIGH. MEDIUM (C4 sem clamp) corrigido; LOW (`await pe` que não esperava nada) corrigido.

## Achados abertos
- LOW: clique de seleção feito durante uma edição em voo que falha é desfeito pelo restauro (`web/fila.js`). Aceito como está.
- LOW opcional: nenhum teste de `deslocar` com falha do runtime (só `remover`).

## Commit
- `6a7ca17`, local, sem push.
