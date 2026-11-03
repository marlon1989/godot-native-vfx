---
type: Session
title: "2026-11-02 — Fase 1 flipbook e flash"
consolidated_by: agent
model: claude-haiku-5-5
abstract: "Fase 1 concluída e commitada (4880a32): flipbook, flash, JSON com erro por linha e recarga ao vivo; checker em três rodadas até APPROVE."
summary: "Plano da Fase 1 aprovado; maker implementou com TDD; checker deu BLOCK duas vezes (testes faltando, faixas do parser, falso positivo do test_loop) e APPROVE na terceira. Portão exit 0 com 6/6 no ctest. Navegador: mudança de escala no JSON apareceu sem recarregar. Commit 4880a32."
keep_tokens: "4880a32, d707b4a, cmake --workflow --preset desktop, 100% tests passed out of 6, FAIL efeito antigo mantido (9 ticks sem wrap): esperado 9, obtido 0"
valid_from: 2026-11-02T23:43:29Z
valid_to: null
cites: []
cited_by: []
---

# Sessão 2026-11-02-02 — Fase 1 flipbook e flash

## Decisões
- cJSON v1.7.18 vendorizado em `third_party/cJSON/` (idêntico ao upstream, licença presente).
- Faixas de valores no parser: `fps` (0, 1000], `scale` > 0, `intensity` [0, 10], `start` [0, 1e6]; `sheet` sem `/`, `\` ou `..`.
- Efeito anterior preservado: o parse grava em `pending` e só copia para `effect` quando o JSON é válido.
- Servidor serve só `vfx/` e `build/web`; `translate_path` não muda estado do handler.

## Marcos
- Plano da Fase 1 aprovado; maker implementou com TDD.
- Checker: BLOCK (testes faltando e faixas), BLOCK (falso positivo no `test_loop`), APPROVE na terceira auditoria.
- Navegador: `"scale"` de 3 para 6 em `vfx/teste.json` refletiu sem recarregar (marca JS preservada); arquivo restaurado depois.
- Commit `4880a32` em `master` (18 arquivos).

## Pendências
- Validar a spritesheet no load (folha inexistente ou `width % frames != 0` só aparece no desenho).
- Achados LOW não tratados: erro em campo da raiz cita linha 1; flash 1 px fora com largura ímpar; recargas concorrentes na página; `_vfx_play`/`_vfx_seek` exportados sem uso.
- Arquivos de memória da Fase 0 e desta fase ainda não commitados.

## Lições
- Ver `.ai/gotchas/preview-reuses-stale-server.md`.
