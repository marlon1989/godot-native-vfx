# Sessão 2026-11-08-07: Lote G4+G5+D-item2 (efac1e5)

- **Spec:** aprovada pelo usuário. G4: edição enfileirada não muta o efeito de um `abrir` posterior. G5: `abrir(c)` sobre `abrir(b)` em voo volta ao estado de antes de `b` se `c` falha. D-item2 se reduziu a G4 (`.catch` de `fecharNaFila` já existia).
- **Commit:** `efac1e5` (`web/abertura.js`, `web/fila.js`, `tests/test_abertura.js`, `tests/test_fila_correcoes.js`).
- **Correção:**
  - `documento` (abertura.js) sobe quando `abrir` grava o efeito novo. `mudar` captura o valor; `mudarAgora` descarta a edição se mudou. Não usa `geracao`: o desfazer (`irPara`) a incrementa, e G4-c exige que edições atrás de um desfazer valham.
  - `abrir` usa `emAbertura` como `anterior` quando há um abrir superado em voo. Falha com reaplicação (`restaurarAbertura`, como `irPara`) só nesse caso.
- **Testes:** RED no HEAD medido: G4-a, G4-b, G5-a, G5-b falharam (pass 16 / fail 4); G4-c verde nos dois lados.
- **Rotas:** testes Red `oraculo` (Opus high); correção `js` (maker Haiku high); revisor `checker-critical` (Sonnet high).
- **Rodadas:** 1 até APPROVE.
- **Checker (LOW):** G5-b era fraco (`erroDe(h)` circular). Ajustado em `tests/test_abertura.js`: `vfx_last_error` devolve o erro só na carga recusada. Mutante sem `mostrar(motivo)` agora falha G5-b.
- **Portão:** [measured] desktop exit=0 (ctest 74/74), web exit=0 (wasm_paridade 1/1), check_rules 0 violações, medido após a correção e antes do ajuste de G5-b. Depois do ajuste, [measured] 92/92 nos testes JS afetados (test_abertura, test_fila_correcoes, test_historico, test_fila_painel, test_low_c, test_novo_restaura). O portão cmake completo não foi rodado de novo após o ajuste.
- **Pendências (LOWs do checker):** teste de `emAbertura` velho após `irPara` recusado; teste do ramo `remontarPainel` do restauro recusado; cadeia de 3 aberturas deixa o estado em `b` (fora da spec); `restaurarAbertura` sem checar `geracao` após o `await` (fora, igual ao `irPara`); `novo()`/`importarGodot()` com a mesma brecha do G4 (fora); edição em voo durante `abrir` empilha no histórico de `b` o estado de `a` (fora).
