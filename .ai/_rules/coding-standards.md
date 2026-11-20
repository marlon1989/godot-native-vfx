---
type: Rule
title: Padrões de Código e Métricas
pinned: true
tier: semantic
applies_to: [c, javascript, python, glsl]
paths: ["src/**/*", "web/**/*", "server/**/*", "shaders/**/*", "tests/**/*"]
enforced_by: compiler-wx-and-linter
abstract: "Funções ≤ 30 linhas, arquivos ≤ 500, ≤ 4 parâmetros, complexidade ≤ 10, early returns, regra no-comments (catraca) e C com warnings como erro."
summary: "Limites estruturais e catraca no-comments para C, JS, GLSL e Python verificados no portão por tools/check_rules.py (.vfx-check-waivers para limites estruturais; .vfx-comment-baseline.json para comentários legados) e warnings como erro (-Wall -Wextra -Werror)."
evidence_count: 4
supporting_sessions: [2026-11-02-01, 2026-11-04-03, 2026-11-04-04, 2026-11-07-01]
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
- **Comentários (`no-comments`):** zero comentários novos em produção e testes; decisões permanentes vão para ADRs em `.ai/decisions/`.
</code_metrics>

## Regra `no-comments` (Catraca por `.vfx-comment-baseline.json`)
- **Teto padrão (`0`):** qualquer arquivo `.c`, `.h`, `.js`, `.py`, `.fs` ou `.vs` fora de `.vfx-comment-baseline.json` (ou novo) tem teto `0`.
- **Catraca gradual:** arquivos legados listados em `.vfx-comment-baseline.json` não podem ultrapassar o teto registrado (`N > TETO` falha `no-comments`). Ao remover comentários, rode `python tools/check_rules.py --update-comment-baseline` para baixar o teto e remover entradas que zeraram (o comando recusa com `exit 1` se qualquer arquivo aumentar).
- **Integridade na árvore inteira:** `python tools/check_rules.py` sem argumentos falha se houver teto folgado (`N < TETO`), entrada `<= 0` ou arquivo ausente no disco em `.vfx-comment-baseline.json`.
- **Allowlist estrita de diretivas:**
  - `.fs` / `.vs`: `// @range <min> <max>` e `// @color` **somente** quando a parte anterior da mesma linha começa com `uniform ` (`^//\s*@(?:range\s+[-+]?\d+(?:\.\d+)?\s+[-+]?\d+(?:\.\d+)?|color)\s*$`).
  - `.py`: docstrings (`STRING`), shebang `#!` apenas na linha 1 coluna 0 (`(1, 0)`) e `# noqa` (`^#\s*noqa\b`, case-insensitive).
  - `.c`, `.h`, `.js`: nenhuma diretiva permitida (literais de string e regexes JS válidos não contam como comentário).

## Garantido por Ferramental
- Build C com `-Wall -Wextra -Werror`; não repetir no bloco `<promoted_rules>`.
- Limites de linhas, parâmetros e `no-comments` auditados por `python tools/check_rules.py` (teste `check_rules` no CTest; gestão da catraca via `--init-comment-baseline` e `--update-comment-baseline`).
