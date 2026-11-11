---
abstract: "Costuras de máquinas de estado JS (2ee2ae1): encapsulamento de edição viva, guarda de geração em aplicar, correção de seleção no gradiente e divisão de M1-c."
summary: "GPT-6.1 Sol / Ponytail Mode (commit 2ee2ae1): web/edicao_viva.js exporta descartarEdicaoViva() e limpa documentoDaViva; web/historico.js delega para descartarEdicaoViva(); web/app.js adiciona guarda de geracao pós-carregarShaders(); web/gradiente.js corrige decremento de ed.sel; tests/test_abertura.js podado para 460L com M1-c isolado em c1/c2; testes dedicados em test_edicao_viva.js e test_gestos.js. Portão: desktop 84/84, web 1/1, check_rules 0."
keep_tokens: "2ee2ae1, costuras-maquinas-estado, descartarEdicaoViva, guarda_geracao, ed.sel, M1-c, test_abertura"
---

# Sessão 2026-11-11-05 — Lote Costuras de Máquinas de Estado JS

- `rota: js / ponytail` — GPT-6.1 Sol high (Ponytail Mode: Lazy Senior Dev / Extreme Minimalism / YAGNI), commit `2ee2ae1`.
- Mudanças em `web/edicao_viva.js`, `web/historico.js`, `web/app.js`, `web/gradiente.js`, `tests/test_abertura.js`, `tests/test_edicao_viva.js`, `tests/test_gestos.js`:
  1. **Encapsulamento Mínimo de Edição Viva (`web/edicao_viva.js` & `web/historico.js`):**
     - `web/edicao_viva.js`: declarada e exportada a função cirúrgica `descartarEdicaoViva()` que zera `fechamento`, `pendente` e `documentoDaViva`. Em `fecharEdicaoVivaDoDocumento()`, adicionado `documentoDaViva = null;` ao final.
     - `web/historico.js`: substituída a manipulação direta de variáveis de outro módulo em `limparHistorico()` por chamada direta a `descartarEdicaoViva()`.
  2. **Guarda de Geração em `aplicar()` (`web/app.js`):**
     - Em `aplicar(completo)`, captura a geração no início (`var minha = geracao;`) e injeta a guarda imediata `if (minha !== geracao) return false;` após `await carregarShaders()`, evitando que uma abertura superada entregue JSON ao runtime C via `vfx_load_json`.
  3. **Correção de Seleção ao Apagar Parada no Gradiente (`web/gradiente.js`):**
     - Em `apagarParadaGradiente(ed, e)`, substituição de decremento cego por verificação de posição relativa: `if (m.perto < ed.sel) ed.sel--; else ed.sel = Math.min(ed.sel, ed.p.length - 1);`.
  4. **Testes Cirúrgicos e Poda de `tests/test_abertura.js`:**
     - `tests/test_abertura.js`: `M1-c` dividido em dois testes atômicos (`M1-c1` para desfazer e `M1-c2` para refazer); podadas linhas em branco e comentários redundantes, reduzindo o arquivo de 500 para 460 linhas (bem abaixo do limite estrito de 500L do `check_rules.py`).
     - `tests/test_edicao_viva.js`: teste cobrindo o descarte e zeragem de `fechamento`, `pendente` e `documentoDaViva`.
     - `tests/test_gestos.js`: teste cobrindo a manutenção da cor selecionada ao remover parada anterior no gradiente.

## Portão pós-commit

- [measured] `node --test tests/test_abertura.js tests/test_edicao_viva.js tests/test_gestos.js tests/test_historico.js`: 54/54 testes passaram, exit 0.
- [measured] `ctest --test-dir build/desktop`: 84/84 testes passaram (100%), exit 0.
- [measured] `ctest --test-dir build/web`: 1/1 teste passou (`wasm_paridade`), exit 0.
- [measured] `python tools/check_rules.py`: 0 violações, 0 exceções usadas, exit 0.

## Pendências abertas

1. Próximos candidatos:
   - `step_one`: interpolação suave em vez de amostra mais próxima em `accelerate`/`damp` (`vfx_particles3d.c`).
   - `trail3d`: linearização do pipeline de rastro.
   - `strip`: monitoramento de estabilidade (0 falhas em ~410 rodadas; S2 aguarda evidência).
   - Barra da timeline cortada em `end`.
   - `graphify-out` desatualizado.
