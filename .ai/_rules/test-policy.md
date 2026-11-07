---
type: Rule
title: Política de Testes e Portão de Saída
pinned: true
tier: semantic
applies_to: ["*"]
paths: ["tests/**/*", "src/**/*", "web/**/*", "server/**/*", "tools/**/*"]
enforced_by: test-gate
abstract: "TDD com evidência obrigatória de saída vermelha, portão estrito desktop+web sem skips silenciosos, recarga limpa e ciclo atômico de servidores."
summary: "Portão único desktop e web via CMake (ambos com ctest). Exige prova de saída vermelha (mutante ou reversão) antes de aceitar o verde."
evidence_count: 14
supporting_sessions: [2026-11-04-01, 2026-11-04-03, 2026-11-04-04, 2026-11-07-01]
generated:
  by: human:architect
  at: 2026-11-04T00:00:00Z
valid_from: 2026-11-02T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes:
    - gotchas/load-json-mantem-frame.md
    - gotchas/preview-reuses-stale-server.md
    - gotchas/bash-heredoc-corrompe-escapes.md
  contradicts: []
cites:
  - _rules/coding-standards.md
  - _rules/critical-constraint.md
cited_by: []
---

# Política de Testes e Portão de Saída

<verification_gate>
Comando oficial e único de saída verde (`exit 0`), executado na raiz do repositório:
`cmake --workflow --preset desktop && cmake --workflow --preset web`
1. **Desktop (`ctest --output-on-failure`):** Compila `libvfxcore` com `-Wall -Wextra -Werror`, executa cada teste C (`test_*.c`), as suítes individuais JS (`js_*`), os validadores de efeitos (`efeito_*`) e os auditores Python (`serve_watcher`, `check_rules`, `exports`, `git_check`).
2. **Web (`emsdk` + `ctest`):** Compila `index.wasm` sem warnings e executa `wasm_paridade` no CTest, confrontando o módulo Wasm real com o `parse_check` nativo (`--schema` e corpus de paridade).
</verification_gate>

<anti_false_positive_rules>
1. **Regra da Saída Vermelha (Red-Green-Revert):** Nenhum teste novo ou bugfix é válido sem evidência literal da saída vermelha (`FAIL` ou `AssertionError` com `exit != 0`). O teste deve falhar antes do código de produção ou contra um mutante cirúrgico na linha protegida (revertendo o mutante em seguida e confirmando o verde). Se o teste passar com o código quebrado, o teste é falso positivo e deve ser corrigido.
2. **Proibido Skip Silencioso (`77`):** Em ambiente local de desenvolvimento, falhas de contexto gráfico, ausência do Node ou fixtures ausentes geram falha imediata (`exit 1`). O código `77` é restrito a ambientes CI sem GPU (`VFX_ALLOW_GL_SKIP=1`) e o skip de Node a `VFX_ALLOW_SKIP=1`.
3. **Invariante de Reuso de Estado (Gotcha: `load-json-mantem-frame`):** O contrato em `tests/test_reload.c` exige que carregar qualquer efeito B após rodar um efeito A produza exatamente o mesmo quadro, byte a byte, que carregar B em instância limpa no mesmo frame. Nenhum subsistema novo pode reter estado residual após `vfx_load_json`.
4. **Ciclo de Vida Atômico de Servidores (Gotcha: `preview-reuses-stale-server`):** Testes de integração baseados em servidores locais (`test_serve.py`) garantem bind/unbind atômico de portas e limpeza de processos órfãos, sem reutilizar servidores em cache.
5. **Integridade de Escapes em Shaders e Scripts (Gotcha: `bash-heredoc-corrompe-escapes`):** É proibido o uso de `Heredoc` do Bash para gerar ou modificar arquivos GLSL (`.fs`) ou JSONs. Use escrita direta de arquivos.
6. **100% Offscreen / Sem Afrouxar Oráculo:** Testes C com Raylib usam `FLAG_WINDOW_HIDDEN` via `tests/harness.h`. É proibido usar oráculo circular, editar `tests/fixtures/**` sem `VFX_UPDATE_BASELINE=1` ou aumentar margens de tolerância para forçar o verde.
</anti_false_positive_rules>