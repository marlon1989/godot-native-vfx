---
type: Gotcha
title: "Remontagem de painel na microtask do blur/change engole Tab e cliques em #painel"
tier: semantic
applies_to: ["web/**/*.js"]
paths: ["web/app.js", "web/painel.js", "web/fila.js"]
enforced_by: tests/test_ui_navegacao.js
abstract: "Com cache de shaders rapido, editar->aplicar->remontarPainel roda na microtask do blur/change antes do Blink focar o proximo campo no Tab ou antes do mouseup/click em summary."
summary: "Tests em Node chamam seed.focus() antes do change; no Chrome/Edge reais, dur.change dispara com activeElement=BODY antes de focar seed, ou mousedown no summary dispara blur->change->campos.innerHTML='' antes de mouseup, perdendo foco e clique."
evidence_count: 1
supporting_sessions: [2026-11-18-06]
valid_from: 2026-11-18T00:00:00Z
valid_to: null
relations:
  causes: []
  fixes: []
  contradicts: []
cites: [_rules/test-policy.md]
cited_by: []
---

# Remontagem na microtask do `blur`/`change` engole `Tab` e clique em `#painel`

## A forma
1. **No `Tab`:** o Blink dispara `blur` e `change` no `<input>` atual com `document.activeElement === document.body`, antes de mover o foco para o próximo campo. Com `carregarShaders()` em cache, `mudarAgora` resolve na microtask imediata e `campos.innerHTML = ""` remove o próximo campo antes de ele receber foco (`activeElement` cai em `<body>`).
2. **No clique:** clicar em `<summary>` ou botão da `#timeline` com outro campo sujo dispara `mousedown` → `blur` → `change` → `remontarPainel()` em ~`0.1ms`, destruindo o nó alvo antes de `mouseup` / `click` (~`20ms`).

## Mitigação
Adiar `remontarPainel()` em `web/app.js` enquanto `cliqueAtivo` (`mousedown` diferente de `activeElement` até `mouseup` + próximo quadro `requestAnimationFrame`) ou `tabAtivo` (`keydown` `Tab` em `#campos` até `setTimeout(..., 0)` após concluir a troca de foco).
