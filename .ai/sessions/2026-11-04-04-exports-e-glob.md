# Sessão 2026-11-04-04: teste de exports e registro por glob

---
consolidated_by: agent
model: claude-haiku-5-5
abstract: "D1-D4 commitados (6dc013c): teste de exports wasm nos dois sentidos e registro por glob de efeitos, C e JS; portão desktop 62/62 e web exit 0."
summary: "Usuário pediu análise das skills pr-audit, github-resolution e pr-post-audit (repo akitaonrails/my-skills) para melhorar os testes. Propostas 1-4 apresentadas; usuário aprovou a 1 (teste de deriva). Implementado: tests/test_exports.py (EXPORTED_FUNCTIONS x ccall de web/*.js, vermelho provado nos dois sentidos), efeitos vfx/*.json, testes tests/test_*.c e test_*.js por glob com CONFIGURE_DEPENDS. Portão desktop 62/62 (antes 60), web exit 0, check_rules 0. Checker (Sonnet high) APPROVE com 1 MEDIUM e 3 LOW. Commit 6dc013c. Sem remoto."
keep_tokens: 900
rota: git + oraculo
---

# Sessão 2026-11-04-04: teste de exports e registro por glob

## Pedido
Analisar as skills `pr-audit`, `github-resolution` e `pr-post-audit` (repo `akitaonrails/my-skills`) para melhorar os testes do projeto. Pedido posteriormente restrito à proposta 1 (teste de deriva).

## Feito
- `tests/test_exports.py` novo: cruza `-sEXPORTED_FUNCTIONS` (CMakeLists.txt) com `ccall("...")` de `web/*.js`, nos dois sentidos. Registrado no CTest como `exports`.
- Vermelho provado por asserção: removendo `_vfx_frame` falhou `test_todo_ccall_esta_exportado`; adicionando `_vfx_fantasma` falhou `test_todo_export_tem_ccall`. CMakeLists restaurado após cada prova.
- `CMakeLists.txt`: efeitos por `file(GLOB ... CONFIGURE_DEPENDS vfx/*.json)`; testes C por `tests/test_*.c` (menos `test_sprite`, que tem registro próprio); testes JS por `tests/test_*.js`. Nomes no CTest inalterados.
- Commit `6dc013c` (Co-Authored-By Haiku 5.5).

## Evidência
- [measured] `cmake --workflow --preset desktop`: exit 0, 62/62 (antes 60).
- [measured] `cmake --workflow --preset web`: exit 0.
- [measured] `python tools/check_rules.py`: 0 violações.
- [reported] Checker Sonnet high: APPROVE. Achados: MEDIUM (glob perde o alarme de teste apagado/renomeado; piso de contagem seria overengineering agora); LOW (ccall comentado conta; `web/*.js` do `foreach` de cópia no CMake segue em lista à mão; `vfx/` com `.json` não-efeito quebra o portão).

## Pendente (não tratado nesta sessão)
- 5 LOWs da lista do `task.md` (não verificados no código).
- Proposta 2 (recarga contratual sobre todos os subsistemas) e 3 (registrar saída vermelha) e 4 (teste Node das exports wasm, [UNCERTAIN]).
- Lista `foreach(js ...)` de cópia para o build web.
