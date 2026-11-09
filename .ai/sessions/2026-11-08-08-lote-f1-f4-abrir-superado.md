# Sessão 2026-11-08-08: Lote F1+F3+F4 e F1b-F1d (83ffe7a, 7042396)

- **Escopo:** itens marcados FORA da spec do G4+G5 (aprovados pelo usuário). F2 ficou fora por decisão do usuário.
- **Commits:** `83ffe7a` (F1 cadeia de abrir, F3 novo/importar, F4 mudarAgora); `7042396` (F1b-F1d, irPara em voo).
- **Correção:**
  - `abrir` usa `emAbertura` como `anterior` sem checar `geracao`.
  - `novo()` e `importarGodot()` sobem `documento`; `novo()` zera `emAbertura`.
  - `mudarAgora` empilha só se `doc === documento`; na falha, sai sem restaurar se `doc !== documento`.
  - `irPara` zera `emAbertura` ao terminar, se for o mais novo (`minha === geracao`), ok ou recusado.
  - Decisão do usuário: `abrir(c)` que falha com `irPara` em voo sobre `abrir(b)` volta ao de antes do abrir (`a`), não a `b.json` com o conteúdo do `irPara`.
- **Testes:** RED medido no HEAD para F1, F3, F4-a, F4-b; F1b, F1c, F1d; F3b, F3c. Mutantes mortos: sem `emAbertura = null` em `novo`, sem `++documento` em `importarGodot`, sem a linha nova em `irPara`.
- **Rotas:** testes Red e revisões em Opus/Sonnet; correção `js` (Haiku high).
- **Rodadas do checker-critical:** BLOCK rodada 1 (emAbertura velho com irPara recusado), BLOCK rodada 2 (dois irPara sobrepostos), APPROVE rodada 3 (teto de 3).
- **Portão:** [measured] desktop exit=0, web exit=0, check_rules 0 violações, medido sobre o código de `7042396` antes do ajuste de comentário em `abertura.js:10`; depois do comentário, 109/109 nos testes JS afetados.
- **Pendências:** (a) dois `irPara` sobre `abrir` em voo deixam `ARQUIVO = b.json` com o conteúdo do segundo; (b) desfazer em voo superado deixa a pilha do histórico adiantada; (c) `restaurarAbertura` sem checar `geracao` depois do `await` (F2, fora); (d) carga de shader superada é ignorada em silêncio.
