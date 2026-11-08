---
consolidated_by: agent
model: claude-haiku-5-5
workstream_id: costuras-maquinas-estado
commit: 05799d2
abstract: "Lote G0e (MA abertura) em 05799d2: geracao, emAbertura e abrir movidos para web/abertura.js; C1 verde antes e depois; checker-critical APPROVE rodada 1."
summary: "Scout (graphify parcial) confirmou aresta abrir->vfx_load_json (real via aplicar, web/app.js:50) e descartou abrir->vfx_seek (só doc). Spec aprovada. Maker: C1 tests/test_abertura.js (8 casos, hash e32f237d) verde no HEAD; extração só movimento; harnesses e shell.html ganham abertura.js antes de app.js. Portão desktop e web exit 0 e check_rules 0 violações, medidos pelo orquestrador. Achado fora de escopo: abrir superada ainda chama vfx_load_json com efeito mais novo."
keep_tokens: 900
---

# Sessão 2026-11-08-02: Lote G0e (MA abertura)

## Estado final real
- Commit `05799d2`. Só movimento: `geracao`, `emAbertura` e `abrir(nome)` saem de `web/app.js` e vão para `web/abertura.js`.
- `irPara`, `novo`, `andarAgora`, `ARQUIVO` e `salvo` ficam em `app.js`.

## Verificação
- [measured] `rtk err cmake --workflow --preset desktop`: "[ok] Command completed successfully (no errors)", exit 0 (orquestrador).
- [measured] `rtk err cmake --workflow --preset web`: exit 0, com aviso de GRAPHICS_API do raylib (não é erro).
- [measured] `python tools/check_rules.py`: "0 violações, 0 exceções usadas".
- [reported] C1 `tests/test_abertura.js`: 8/8 no HEAD e depois da extração (maker). Mutantes mortos: remover `emAbertura = anterior`; remover a guarda da restauração (caso e3).
- [reported] Checker-critical: APPROVE rodada 1. Movimento conferido byte a byte contra `HEAD:web/app.js`.
- [inferred] `node --test tests/*.js` solto dá 12 falhas pré-existentes (`parse_check` ausente, `build/web` velho); não são regressão.

## Verificação de grafo (scout)
- Aresta `abrir()->vfx_load_json()`: real, via `aplicar()` (`web/app.js:50`).
- Aresta `abrir()->vfx_seek()`: só referência em `.ai/sessions/2026-11-07-09-reflect-e-teto.md`; não é caminho de código.
- Grafo atualizado só para código (135 arquivos AST); 66 docs/imagens não reextraídos. Variáveis de estado não estão no grafo.

## Achados fora de escopo (backlog)
- `abrir()` superada que chega até `aplicar` ainda chama `vfx_load_json` com o `efeito` global mais novo. Se o runtime recusar, `aplicar` mostra erro sem guarda de geração. Preservado do HEAD, não agravado pelo movimento.
- LOW de cobertura: nenhum teste mata o mutante que remove `limparHistorico` no caminho de `abrir()` superada aceita; `selecionada = -1` sobrevive.

## Não feito
- Nenhuma correção de comportamento. G1+G2 é o próximo lote, ainda sem spec.
- Pendências fora da workstream seguem: teste `strip` instável, alcance das faíscas, ajustes do cilindro.
