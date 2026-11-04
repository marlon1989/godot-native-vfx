---
type: Rule
title: Política de Testes e Portão de Saída
pinned: true
tier: semantic
applies_to: ["*"]
paths: ["tests/**/*", "src/**/*", "web/**/*", "server/**/*"]
enforced_by: test-gate
abstract: "TDD com prova de reversão, portão estrito sem skips silenciosos, blindagem contra reuso de estado, ciclo de vida atômico de servidores e integridade de escapes em shaders."
summary: "Portão único desktop e web via CMake. Proibido skip (77) em desenvolvimento local. Invariantes mandatórias extraídas diretamente dos gotchas históricos do repositório."
evidence_count: 9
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
1. **Desktop (`ctest --output-on-failure`):** Compila `libvfxcore` com `-Wall -Wextra -Werror`, executa o CTest isolando cada teste binário C, as suítes individuais JS (`js_*`) e o validador Python (`serve_watcher`).
2. **Web (`emsdk`):** Compila `index.wasm` sem warnings e valida a integridade da ponte de funções exportadas.
</verification_gate>

<anti_false_positive_rules>
1. **Red-Green-Revert-Green:** O teste deve falhar antes do código de produção. Após o verde, reverta temporariamente a linha crítica do fix e reexecute para provar que o teste falha pelo motivo exato esperado.
2. **Proibido Skip Silencioso (`77`):** Em ambiente local de desenvolvimento, falhas de contexto gráfico ou fixtures geram falha imediata (`exit 1`). O código `77` é restrito a ambientes CI sem GPU mediante variável explícita (`VFX_ALLOW_GL_SKIP=1`).
3. **Invariante de Reuso de Estado (Gotcha: `load-json-mantem-frame`):** Todo subsistema (`particles`, `trail`, `glow`, `shader`) deve possuir teste cobrindo o carregamento de um novo JSON sobre uma struct/instância previamente avançada no tempo. É expressamente proibido reter lixo de frames, partículas órfãs ou *uniforms* anteriores após um novo `vfx_load_json`.
4. **Ciclo de Vida Atômico de Servidores (Gotcha: `preview-reuses-stale-server`):** Testes de integração baseados em servidores locais (como `test_serve.py`) devem garantir bind/unbind atômico de portas e limpeza estrita de processos órfãos. Nunca execute assertions contra servidores mantidos em cache de execuções anteriores.
5. **Integridade de Escapes em Shaders e Scripts (Gotcha: `bash-heredoc-corrompe-escapes`):** É proibido o uso de comandos complexos via `Heredoc` do Bash para gerar ou modificar arquivos GLSL (`.fs`) ou JSONs de efeitos. Edições em shaders e arquivos estruturados devem ser feitas por ferramentas atômicas de escrita de arquivos para blindar barras invertidas e caracteres de escape contra corrupção por shell.
6. **100% Offscreen / Headless:** Testes C com Raylib devem utilizar estritamente `FLAG_WINDOW_HIDDEN` via `tests/harness.h`, sem abrir janelas visíveis ou interferir no desktop do sistema operacional.
</anti_false_positive_rules>