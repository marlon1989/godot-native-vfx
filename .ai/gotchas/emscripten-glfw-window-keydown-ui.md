---
type: Gotcha
title: "Emscripten GLFW intercepta keydown em window com captura e bloqueia Tab/Backspace da UI"
tier: semantic
applies_to: ["web/**/*.js", "web/shell.html"]
paths: ["web/shell.html", "web/app.js", "src/main.c"]
enforced_by: tests/test_ui_navegacao.js
abstract: "GLFW.onKeydown no Emscripten registra capture em window e chama preventDefault em Tab/Backspace alem de vazar teclas (t) para o canvas mesmo dentro de inputs."
summary: "Mock de DOM em Node nao executa GLFW.onKeydown. Ao vivo no Edge, Tab e Backspace em inputs de #painel tinham defaultPrevented=true e digitar 't' alternava stage_set_target; isolarTeclasDoCanvas filtra listeners capture fora do canvas."
evidence_count: 1
supporting_sessions: [2026-11-18-06]
valid_from: 2026-11-18T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites: [decisions/0001-stack-architecture.md]
cited_by: []
---

# Emscripten `GLFW` intercepta `keydown` em `window` com captura

## O problema
O runtime WebAssembly gerado pelo Emscripten (`GLFW.onKeydown` em `index.js`) registra `window.addEventListener("keydown", GLFW.onKeydown, true)` globalmente (capture phase) e executa `event.preventDefault()` para `Tab` e `Backspace` sem verificar `event.target`. Além disso, atalhos globais de `main.c` (`IsKeyPressed(KEY_T)`) disparam ao digitar em campos de texto da UI.

## Por que escapa em testes Node
Harnesses em Node (`vm.createContext`) não carregam `index.js` nem o runtime GLFW; `Tab` parece funcionar nos mocks enquanto falha no browser real.

## Mitigação
Em `web/shell.html` (antes de `{{{ SCRIPT }}}`), chamar `isolarTeclasDoCanvas(window)` (`web/app.js`), encapsulando listeners de `keydown`/`keypress`/`keyup` registrados com `capture === true` para ignorar eventos cujo `target` esteja em `#painel, #timeline, #erro`.
