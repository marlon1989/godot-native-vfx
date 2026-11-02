---
type: Rule
title: Padrões de Código e Métricas
pinned: true
tier: semantic
applies_to: [c, javascript, python, glsl]
paths: ["src/**/*", "web/**/*", "server/**/*", "shaders/**/*", "tests/**/*"]
enforced_by: compiler-wx-and-linter
abstract: "Funções ≤ 30 linhas, arquivos ≤ 500, ≤ 4 parâmetros, complexidade ≤ 10, early returns; C com warnings como erro."
summary: "Limites estruturais para C (runtime), JS (painéis) e Python (servidor). Warnings tratados como erro no build (-Wall -Wextra -Werror). Ferramentas de lint concretas serão fixadas na Fase 0."
evidence_count: 1
generated:
  by: human:architect
  at: 2026-11-02T00:00:00Z
valid_from: 2026-11-02T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites: []
cited_by: []
---

# Padrões de Código e Métricas

<code_metrics>
- **Funções:** ≤ 30 linhas.
- **Arquivos:** ≤ 500 linhas (extrair módulo ao chegar a 450).
- **Parâmetros:** ≤ 4 por função.
- **Complexidade ciclomática:** ≤ 10.
- **Fluxo:** early returns e guardas; aninhamento ≤ 2 níveis.
</code_metrics>

## Garantido por Ferramental
- Build C com `-Wall -Wextra -Werror`; não repetir no bloco `<promoted_rules>`.
