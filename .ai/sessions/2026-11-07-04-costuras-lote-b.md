# Sessão 2026-11-07-04 — costuras das máquinas de estado e Lote B (M1)

---
consolidated_by: agent
model: claude-haiku-5-5
abstract: "Mapa de 13 máquinas implícitas verificado (bugs: M1, M2, M4, M9); Lote B/M1 em c9516d1, checker APPROVE na rodada 1."
summary: "Verificação só leitura do mapa: graphify localiza funções mas não variáveis; M6 inalcançável (vfx_play(1) sempre), M3/M7/M8/M10/M11 intencionais. Decisões do usuário: M7, M10 e M3 mantidos; M9 deve avisar na barra. Lotes: B (M1), C (M4), D (M2), F (M9); Lote E removido. Lote B: andarHistorico usa emAbertura.efeito como atual; testes C1/C2 no #12."
keep_tokens: "c9516d1, emAbertura.minha === geracao, 26 pass, maker Sonnet high, checker Sonnet high, rodada 1"
---

## Ocorrido
- Verificação das costuras (tabela no `task.md`, seção 2). [measured] leitura de `web/app.js`, `web/curva.js`, `web/gradiente.js`, `web/timeline.js`, `web/painel.js`, `src/vfx.c`, `src/vfx_shader.c`, `src/vfx_screen.c`, `src/vfx_glow.c`, `src/vfx_3d.c`, `src/vfx_material3d.c`, `src/vfx_json.c`, `server/serve.py`.
- Lote B (rota `js` subida um nível): maker Sonnet high, checker Sonnet high, APPROVE na rodada 1. [reported] node 26/26, check_rules 0, portão desktop + web exit 0. Mutantes mortos: sem `atualizarMarcador` (C1), revertendo `andarHistorico` (C2), `abrindo` sempre nulo (C2).
- LOW fora da spec: `fecharEdicaoViva()` com `abrir()` em voo pode empilhar o estado de `a` (pendência no `task.md`).
