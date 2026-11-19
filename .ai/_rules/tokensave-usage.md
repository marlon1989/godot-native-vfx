---
type: Rule
title: "Uso Cirúrgico do TokenSave (e Vetos Operacionais)"
tier: semantic
applies_to: ["*"]
paths: [".tokensave/**/*", "src/**/*", "web/**/*", "tools/dispatch.ps1"]
enforced_by: none
abstract: "TokenSave é só leitura efêmera no @manager/@scout (callers/impact/body/CLI health); proibido area='memory', edições e uso em workers headless."
summary: "Limpeza 2026-11-19: graphify-out removido; .tokensave/config.json exclui third_party, shaders/*.fs, sprites, fixtures, godot_ref e .ai; queryignore suprime tests/**, *.md e *.json."
evidence_count: 1
valid_from: 2026-11-19T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites:
  - _rules/critical-constraint.md
cited_by: []
---

# Uso Cirúrgico do TokenSave (e Vetos Operacionais)

1. **Papel permitido:** apenas leitura efêmera por `@manager`/`@scout` interativo para raio de impacto (`tokensave_callers`, `tokensave_callees`, `tokensave_impact`), leitura pontual de função/struct (`tokensave_body`) e auditoria periódica (`tokensave_circular`, `tokensave_coupling`, `tokensave_hotspots`, `tokensave tool health`).
2. **Frescor obrigatório:** se aparecer `WARNING: ... last synced` ou existir `.tokensave/dirty`, rode `tokensave sync` antes de confiar no grafo.
3. **Proibições absolutas:**
   - Proibido `tokensave_more(area="memory")` e `tokensave_str_replace` (viola Invariante #1: texto no git é a verdade).
   - Manter o veto a `tokensave`/`graphify`/`caveman` em workers headless (`tools/dispatch.ps1`).
   - Não chamar `tokensave_health` nem `tokensave_dead_code` via MCP `graph_root` (falham em SQLite `read_only=true`; usar `tokensave tool health` / `tokensave tool dead_code` no CLI) e evitar `tokensave_test_risk` via MCP (timeout de 3m).
4. **Zonas cegas (exigem `rg` ou leitura do arquivo):** estado global JS (`efeitoDoPainel`, `paused`), ponteiros de função em C (`on_log`), fronteira C↔WASM↔JS (`ccall`/`_vfx_*`) e `shaders/*.fs` (excluídos do índice).
5. **Escopo do `.tokensave/queryignore`:** suprime `tests/**`, `tools/godot_ref/**`, `*.md` e `*.json` em `tokensave_search`/`tokensave_context` (inclusive com `path_include`), mantendo `tests/` visível em `tokensave_impact`/`tokensave_callers`.
