# Sessão 2026-11-07-05 — costuras das máquinas de estado, Lote C (M4)

---
consolidated_by: agent
model: claude-haiku-5-5
abstract: "Lote C (M4) em 5c735ce: pointercancel restaura o estado de antes do pointerdown na curva e no gradiente (inclui ed.sel); checker APPROVE na rodada 1."
summary: "onpointercancel em web/curva.js e web/gradiente.js zera ed.i, restaura ed.p (tira o ponto criado no pointerdown) e não chama aoMudar; no gradiente também ed.sel e os controles de cor/alfa. 4 testes novos em tests/test_low_c.js. Escopo extra (ed.sel) aprovado pelo usuário após achado do maker. O achado das 16 paradas e os LOWs do checker ficaram como pendência."
keep_tokens: "5c735ce, ed.antes, ed.selAntes, sincronizarGradiente, 30 pass, maker Haiku high, checker Sonnet high, rodada 1"
---

## Ocorrido
- Lote C (rota `js`): maker Haiku high, checker Sonnet high, APPROVE na rodada 1. Spec aprovada pelo usuário; o maker achou que `ed.sel` não voltava no cancel do gradiente e o usuário aprovou corrigir no mesmo lote.
- [measured] `VFX_PARSE_CHECK=build/desktop/parse_check.exe node --test tests/test_low_c.js`: 30 pass, 0 fail; `python tools/check_rules.py`: 0 violações; portão `cmake --workflow --preset desktop` 65/65 e `--preset web` 1/1, exit 0 (rodado pelo orquestrador).
- [reported] RED no HEAD `c9516d1`: 4 falhas, 26 passam; mutantes mortos: sem `onpointercancel`, sem restaurar `ed.p`, sem restaurar `ed.sel`, sem `sincronizarGradiente`, sem o guard `ed.i < 0`, `antes` capturado depois do `adicionar` (maker e checker).
- Pendências fora da spec (viram itens no `task.md`): gradiente com 16 paradas faz `ed.sel = -1` e lança TypeError; LOWs do checker sobre `contextmenu`/`cor`/`alfa` no meio do arrasto, segundo `pointerdown` e cobertura do cancel em ponto existente; `tests/test_low_c.js` com 486 linhas (> 450), extrair para `tests/test_gestos.js` na próxima adição.
- `node --test tests/test_low_c.js` só passa com `VFX_PARSE_CHECK` definido, como o ctest.
